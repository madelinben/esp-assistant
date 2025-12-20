-- ESP32 Assistant SQLite Database Schema (Embedded/Simplified)
-- Version: 1.0 (Embedded)
-- Optimized for ESP32 with limited SQLite parser stack

-- Enable foreign keys
PRAGMA foreign_keys = ON;

-- ============================================================
-- USERS TABLE
-- ============================================================
CREATE TABLE IF NOT EXISTS users (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    username TEXT NOT NULL UNIQUE,
    password_hash TEXT NOT NULL,
    password_salt TEXT NOT NULL,
    pin_hash TEXT,
    pin_salt TEXT,
    display_name TEXT,
    profile_image_path TEXT,
    created_at INTEGER NOT NULL,
    last_login INTEGER,
    is_active INTEGER DEFAULT 1,
    preferences TEXT
);

CREATE INDEX IF NOT EXISTS idx_users_username ON users(username);
CREATE INDEX IF NOT EXISTS idx_users_active ON users(is_active);

-- ============================================================
-- APPS TABLE
-- ============================================================
CREATE TABLE IF NOT EXISTS apps (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    app_name TEXT NOT NULL UNIQUE,
    display_name TEXT NOT NULL,
    description TEXT,
    icon_path TEXT,
    is_system_app INTEGER DEFAULT 0,
    created_at INTEGER NOT NULL
);

-- Pre-populate with built-in apps
INSERT OR IGNORE INTO apps (id, app_name, display_name, description, is_system_app, created_at) VALUES
    (1, 'spotify', 'Spotify', 'Music streaming', 0, strftime('%s', 'now')),
    (2, 'slack', 'Slack', 'Team communication', 0, strftime('%s', 'now')),
    (3, 'home_assistant', 'Home Assistant', 'Smart home control', 0, strftime('%s', 'now')),
    (4, 'settings', 'Settings', 'Device settings', 1, strftime('%s', 'now'));

-- ============================================================
-- USER_APPS TABLE (Many-to-Many)
-- ============================================================
CREATE TABLE IF NOT EXISTS user_apps (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    user_id INTEGER NOT NULL,
    app_id INTEGER NOT NULL,
    is_enabled INTEGER DEFAULT 1,
    display_order INTEGER DEFAULT 0,
    added_at INTEGER NOT NULL,
    FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE,
    FOREIGN KEY (app_id) REFERENCES apps(id) ON DELETE CASCADE,
    UNIQUE(user_id, app_id)
);

CREATE INDEX IF NOT EXISTS idx_user_apps_user ON user_apps(user_id);

-- ============================================================
-- APP_CREDENTIALS TABLE
-- ============================================================
CREATE TABLE IF NOT EXISTS app_credentials (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    user_id INTEGER NOT NULL,
    app_id INTEGER NOT NULL,
    credential_type TEXT NOT NULL,
    credential_key TEXT NOT NULL,
    credential_value TEXT NOT NULL,
    encryption_iv TEXT NOT NULL,
    expires_at INTEGER,
    created_at INTEGER NOT NULL,
    updated_at INTEGER NOT NULL,
    FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE,
    FOREIGN KEY (app_id) REFERENCES apps(id) ON DELETE CASCADE,
    UNIQUE(user_id, app_id, credential_key)
);

-- ============================================================
-- DEVICE_SETTINGS TABLE
-- ============================================================
CREATE TABLE IF NOT EXISTS device_settings (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    setting_category TEXT NOT NULL,
    setting_key TEXT NOT NULL,
    setting_value TEXT NOT NULL,
    setting_type TEXT NOT NULL,
    updated_at INTEGER NOT NULL,
    UNIQUE(setting_category, setting_key)
);

-- Default settings
INSERT OR IGNORE INTO device_settings (setting_category, setting_key, setting_value, setting_type, updated_at) VALUES
    ('display', 'brightness', '80', 'int', strftime('%s', 'now')),
    ('display', 'theme', 'dark', 'string', strftime('%s', 'now')),
    ('audio', 'volume', '50', 'int', strftime('%s', 'now'));

-- ============================================================
-- DATABASE METADATA
-- ============================================================
CREATE TABLE IF NOT EXISTS db_metadata (
    key TEXT PRIMARY KEY,
    value TEXT NOT NULL,
    updated_at INTEGER NOT NULL
);

INSERT OR IGNORE INTO db_metadata (key, value, updated_at) VALUES
    ('schema_version', '1.0-embedded', strftime('%s', 'now'));
