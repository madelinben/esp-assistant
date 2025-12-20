-- ESP32 Assistant SQLite Database Schema
-- Version: 1.0
-- Date: 2025-10-19
--
-- This schema defines the database structure for the ESP32-S3-Touch-LCD Assistant
-- All sensitive data (tokens, passwords) should be encrypted using AES-256-CBC

-- Enable foreign keys
PRAGMA foreign_keys = ON;

-- ============================================================
-- USERS TABLE
-- ============================================================
CREATE TABLE IF NOT EXISTS users (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    username TEXT NOT NULL UNIQUE,
    password_hash TEXT NOT NULL,              -- PBKDF2 hashed password
    password_salt TEXT NOT NULL,              -- Salt for password hashing
    pin_hash TEXT,                            -- Hashed 4-digit PIN for quick login
    pin_salt TEXT,                            -- Salt for PIN hashing
    display_name TEXT,
    profile_image_path TEXT,                  -- Path to profile image on SD card
    created_at INTEGER NOT NULL,              -- Unix timestamp
    last_login INTEGER,                       -- Unix timestamp
    is_active INTEGER DEFAULT 1,              -- 0 = inactive, 1 = active
    preferences TEXT                          -- JSON string of user preferences
);

-- Create index on username for faster lookups
CREATE INDEX IF NOT EXISTS idx_users_username ON users(username);
CREATE INDEX IF NOT EXISTS idx_users_active ON users(is_active);

-- ============================================================
-- USER_SESSIONS TABLE
-- ============================================================
CREATE TABLE IF NOT EXISTS user_sessions (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    user_id INTEGER NOT NULL,
    session_token TEXT NOT NULL UNIQUE,
    created_at INTEGER NOT NULL,              -- Unix timestamp
    expires_at INTEGER NOT NULL,              -- Unix timestamp
    last_activity INTEGER NOT NULL,           -- Unix timestamp
    FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE
);

CREATE INDEX IF NOT EXISTS idx_sessions_token ON user_sessions(session_token);
CREATE INDEX IF NOT EXISTS idx_sessions_user ON user_sessions(user_id);

-- ============================================================
-- APPS TABLE
-- ============================================================
CREATE TABLE IF NOT EXISTS apps (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    app_name TEXT NOT NULL UNIQUE,            -- 'spotify', 'slack', 'home_assistant', etc.
    display_name TEXT NOT NULL,               -- 'Spotify', 'Slack', 'Home Assistant'
    description TEXT,
    icon_path TEXT,                           -- Path to app icon on SD card
    is_system_app INTEGER DEFAULT 0,          -- 0 = user app, 1 = system app
    created_at INTEGER NOT NULL
);

-- Pre-populate with built-in apps
INSERT OR IGNORE INTO apps (id, app_name, display_name, description, is_system_app, created_at) VALUES
    (1, 'spotify', 'Spotify', 'Music streaming and playback control', 0, strftime('%s', 'now')),
    (2, 'slack', 'Slack', 'Team communication and notifications', 0, strftime('%s', 'now')),
    (3, 'home_assistant', 'Home Assistant', 'Smart home device control', 0, strftime('%s', 'now')),
    (4, 'weather', 'Weather', 'Weather forecasts', 0, strftime('%s', 'now')),
    (5, 'calendar', 'Calendar', 'Google Calendar integration', 0, strftime('%s', 'now')),
    (6, 'settings', 'Settings', 'Device and app settings', 1, strftime('%s', 'now'));

-- ============================================================
-- USER_APPS TABLE (Many-to-Many)
-- ============================================================
CREATE TABLE IF NOT EXISTS user_apps (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    user_id INTEGER NOT NULL,
    app_id INTEGER NOT NULL,
    is_enabled INTEGER DEFAULT 1,             -- 0 = disabled, 1 = enabled
    display_order INTEGER DEFAULT 0,          -- Order in app grid
    added_at INTEGER NOT NULL,                -- Unix timestamp
    FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE,
    FOREIGN KEY (app_id) REFERENCES apps(id) ON DELETE CASCADE,
    UNIQUE(user_id, app_id)
);

CREATE INDEX IF NOT EXISTS idx_user_apps_user ON user_apps(user_id);
CREATE INDEX IF NOT EXISTS idx_user_apps_enabled ON user_apps(is_enabled);

-- ============================================================
-- APP_CREDENTIALS TABLE
-- ============================================================
CREATE TABLE IF NOT EXISTS app_credentials (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    user_id INTEGER NOT NULL,
    app_id INTEGER NOT NULL,
    credential_type TEXT NOT NULL,            -- 'api_token', 'oauth_token', 'password', 'api_key'
    credential_key TEXT NOT NULL,             -- e.g., 'access_token', 'refresh_token', 'api_key'
    credential_value TEXT NOT NULL,           -- ENCRYPTED VALUE (AES-256-CBC)
    encryption_iv TEXT NOT NULL,              -- Initialization vector for decryption
    expires_at INTEGER,                       -- Unix timestamp (NULL = never expires)
    created_at INTEGER NOT NULL,
    updated_at INTEGER NOT NULL,
    FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE,
    FOREIGN KEY (app_id) REFERENCES apps(id) ON DELETE CASCADE,
    UNIQUE(user_id, app_id, credential_key)
);

CREATE INDEX IF NOT EXISTS idx_credentials_user_app ON app_credentials(user_id, app_id);

-- ============================================================
-- APP_CONFIG TABLE
-- ============================================================
CREATE TABLE IF NOT EXISTS app_config (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    user_id INTEGER NOT NULL,
    app_id INTEGER NOT NULL,
    config_key TEXT NOT NULL,
    config_value TEXT NOT NULL,               -- JSON string or plain text
    created_at INTEGER NOT NULL,
    updated_at INTEGER NOT NULL,
    FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE,
    FOREIGN KEY (app_id) REFERENCES apps(id) ON DELETE CASCADE,
    UNIQUE(user_id, app_id, config_key)
);

CREATE INDEX IF NOT EXISTS idx_config_user_app ON app_config(user_id, app_id);

-- ============================================================
-- NOTIFICATIONS TABLE
-- ============================================================
CREATE TABLE IF NOT EXISTS notifications (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    user_id INTEGER NOT NULL,
    app_id INTEGER,                           -- NULL for system notifications
    notification_type TEXT NOT NULL,          -- 'info', 'warning', 'error', 'message'
    title TEXT NOT NULL,
    message TEXT NOT NULL,
    icon_path TEXT,
    is_read INTEGER DEFAULT 0,
    is_dismissed INTEGER DEFAULT 0,
    priority INTEGER DEFAULT 0,               -- 0 = normal, 1 = high, 2 = urgent
    created_at INTEGER NOT NULL,
    read_at INTEGER,
    dismissed_at INTEGER,
    FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE,
    FOREIGN KEY (app_id) REFERENCES apps(id) ON DELETE SET NULL
);

CREATE INDEX IF NOT EXISTS idx_notifications_user ON notifications(user_id);
CREATE INDEX IF NOT EXISTS idx_notifications_unread ON notifications(is_read, user_id);
CREATE INDEX IF NOT EXISTS idx_notifications_created ON notifications(created_at DESC);

-- ============================================================
-- DEVICE_SETTINGS TABLE
-- ============================================================
CREATE TABLE IF NOT EXISTS device_settings (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    setting_category TEXT NOT NULL,           -- 'display', 'audio', 'network', 'power'
    setting_key TEXT NOT NULL,
    setting_value TEXT NOT NULL,
    setting_type TEXT NOT NULL,               -- 'string', 'int', 'bool', 'float'
    updated_at INTEGER NOT NULL,
    UNIQUE(setting_category, setting_key)
);

-- Pre-populate with default settings
INSERT OR IGNORE INTO device_settings (setting_category, setting_key, setting_value, setting_type, updated_at) VALUES
    ('display', 'brightness', '80', 'int', strftime('%s', 'now')),
    ('display', 'sleep_timeout', '30', 'int', strftime('%s', 'now')),
    ('display', 'theme', 'dark', 'string', strftime('%s', 'now')),
    ('audio', 'volume', '50', 'int', strftime('%s', 'now')),
    ('audio', 'mute', '0', 'bool', strftime('%s', 'now')),
    ('power', 'auto_sleep', '1', 'bool', strftime('%s', 'now')),
    ('power', 'battery_saver', '0', 'bool', strftime('%s', 'now')),
    ('network', 'wifi_ssid', '', 'string', strftime('%s', 'now')),
    ('network', 'wifi_password', '', 'string', strftime('%s', 'now'));

-- ============================================================
-- CACHE TABLE (Optional - for API response caching)
-- ============================================================
CREATE TABLE IF NOT EXISTS cache (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    cache_key TEXT NOT NULL UNIQUE,
    cache_value TEXT NOT NULL,
    expires_at INTEGER NOT NULL,              -- Unix timestamp
    created_at INTEGER NOT NULL
);

CREATE INDEX IF NOT EXISTS idx_cache_key ON cache(cache_key);
CREATE INDEX IF NOT EXISTS idx_cache_expires ON cache(expires_at);

-- ============================================================
-- DATABASE METADATA
-- ============================================================
CREATE TABLE IF NOT EXISTS db_metadata (
    key TEXT PRIMARY KEY,
    value TEXT NOT NULL,
    updated_at INTEGER NOT NULL
);

INSERT OR IGNORE INTO db_metadata (key, value, updated_at) VALUES
    ('schema_version', '1.0', strftime('%s', 'now')),
    ('created_at', strftime('%s', 'now'), strftime('%s', 'now')),
    ('last_migration', 'initial', strftime('%s', 'now'));

-- ============================================================
-- CLEANUP TRIGGERS
-- ============================================================

-- Auto-delete expired sessions
CREATE TRIGGER IF NOT EXISTS cleanup_expired_sessions
AFTER INSERT ON user_sessions
BEGIN
    DELETE FROM user_sessions WHERE expires_at < strftime('%s', 'now');
END;

-- Auto-delete expired cache entries
CREATE TRIGGER IF NOT EXISTS cleanup_expired_cache
AFTER INSERT ON cache
BEGIN
    DELETE FROM cache WHERE expires_at < strftime('%s', 'now');
END;

-- Update timestamps on credential updates
CREATE TRIGGER IF NOT EXISTS update_credential_timestamp
AFTER UPDATE ON app_credentials
BEGIN
    UPDATE app_credentials SET updated_at = strftime('%s', 'now') WHERE id = NEW.id;
END;

-- Update timestamps on config updates
CREATE TRIGGER IF NOT EXISTS update_config_timestamp
AFTER UPDATE ON app_config
BEGIN
    UPDATE app_config SET updated_at = strftime('%s', 'now') WHERE id = NEW.id;
END;

-- ============================================================
-- VIEWS FOR COMMON QUERIES
-- ============================================================

-- View for user app list with details
CREATE VIEW IF NOT EXISTS v_user_app_list AS
SELECT
    ua.user_id,
    ua.app_id,
    a.app_name,
    a.display_name,
    a.description,
    a.icon_path,
    ua.is_enabled,
    ua.display_order
FROM user_apps ua
JOIN apps a ON ua.app_id = a.id
WHERE ua.is_enabled = 1
ORDER BY ua.display_order ASC;

-- View for unread notifications
CREATE VIEW IF NOT EXISTS v_unread_notifications AS
SELECT
    n.id,
    n.user_id,
    n.app_id,
    a.app_name,
    a.display_name AS app_display_name,
    n.notification_type,
    n.title,
    n.message,
    n.priority,
    n.created_at
FROM notifications n
LEFT JOIN apps a ON n.app_id = a.id
WHERE n.is_read = 0 AND n.is_dismissed = 0
ORDER BY n.priority DESC, n.created_at DESC;

-- ============================================================
-- DESKTOP_ACTIONS TABLE (Desktop Launcher App)
-- ============================================================
CREATE TABLE IF NOT EXISTS desktop_actions (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    user_id INTEGER NOT NULL,
    label TEXT NOT NULL,                      -- Display label (e.g., "Copy", "Play")
    icon TEXT,                                 -- Icon path/name
    action_type INTEGER NOT NULL,             -- 0=Keyboard, 1=LaunchApp, 2=Execute, 3=Media, 4=Clipboard, 5=Macro
    category INTEGER NOT NULL,                -- 0=Productivity, 1=Apps, 2=Media, 3=Dev, 4=System, 5=Custom
    command TEXT NOT NULL,                    -- Command to execute (e.g., "CTRL+C", "chrome.exe")
    enabled INTEGER DEFAULT 1,                -- 0 = disabled, 1 = enabled
    sort_order INTEGER DEFAULT 0,             -- Display order in grid
    created_at INTEGER NOT NULL DEFAULT (strftime('%s', 'now')),
    updated_at INTEGER NOT NULL DEFAULT (strftime('%s', 'now')),
    FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE
);

CREATE INDEX IF NOT EXISTS idx_desktop_actions_user ON desktop_actions(user_id);
CREATE INDEX IF NOT EXISTS idx_desktop_actions_category ON desktop_actions(category);
CREATE INDEX IF NOT EXISTS idx_desktop_actions_enabled ON desktop_actions(enabled);

-- Trigger to update updated_at timestamp
CREATE TRIGGER IF NOT EXISTS trg_desktop_actions_updated_at
AFTER UPDATE ON desktop_actions
FOR EACH ROW
BEGIN
    UPDATE desktop_actions SET updated_at = strftime('%s', 'now') WHERE id = NEW.id;
END;

-- View for user's active desktop actions
CREATE VIEW IF NOT EXISTS v_user_desktop_actions AS
SELECT
    da.id,
    da.user_id,
    da.label,
    da.icon,
    da.action_type,
    da.category,
    da.command,
    da.sort_order,
    da.created_at,
    da.updated_at
FROM desktop_actions da
WHERE da.enabled = 1
ORDER BY da.category ASC, da.sort_order ASC;

-- ============================================================
-- END OF SCHEMA
-- ============================================================
