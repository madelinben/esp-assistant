#!/usr/bin/env bash
#
# ESP32 Assistant Database Seeding Script
# =========================================
# This script creates a user and optionally seeds app credentials
#
# Usage:
#   ./run-seed.sh
#   ./run-seed.sh --user username --password password --auto-apps
#
# Interactive mode will prompt for all inputs
# --auto-apps will enable all built-in apps automatically

set -e  # Exit on error

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Script directory
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DATA_DIR="$SCRIPT_DIR/data"
SCRIPTS_DIR="$SCRIPT_DIR/scripts"
DB_FILE="$DATA_DIR/database/assistant.db"
SCHEMA_FILE="$DATA_DIR/schema.sql"

# Ensure required directories exist
mkdir -p "$DATA_DIR/database"
mkdir -p "$SCRIPTS_DIR"

# ==============================================================================
# UTILITY FUNCTIONS
# ==============================================================================

print_header() {
    echo -e "${BLUE}"
    echo "╔════════════════════════════════════════════════════════════════╗"
    echo "║         ESP32 Assistant Database Seeding Tool                  ║"
    echo "║         Version 1.0 - ESP32-S3-Touch-LCD-1.85C                 ║"
    echo "╚════════════════════════════════════════════════════════════════╝"
    echo -e "${NC}"
}

print_success() {
    echo -e "${GREEN}✔ $1${NC}"
}

print_error() {
    echo -e "${RED}✖ $1${NC}"
}

print_warning() {
    echo -e "${YELLOW}⚠ $1${NC}"
}

print_info() {
    echo -e "${BLUE}ℹ $1${NC}"
}

# Check if sqlite3 is installed
check_sqlite() {
    if ! command -v sqlite3 &> /dev/null; then
        print_error "sqlite3 is not installed!"
        print_info "Install it with:"
        print_info "  Ubuntu/Debian: sudo apt-get install sqlite3"
        print_info "  macOS: brew install sqlite3"
        print_info "  Windows: Download from https://www.sqlite.org/download.html"
        exit 1
    fi
}

# Initialize database with schema
init_database() {
    if [ -f "$DB_FILE" ]; then
        print_warning "Database already exists at: $DB_FILE"
        read -p "Do you want to recreate it? This will DELETE all data! [y/N]: " -n 1 -r
        echo
        if [[ $REPLY =~ ^[Yy]$ ]]; then
            rm -f "$DB_FILE"
            print_info "Deleted existing database"
        else
            print_info "Using existing database"
            return 0
        fi
    fi

    if [ ! -f "$SCHEMA_FILE" ]; then
        print_error "Schema file not found: $SCHEMA_FILE"
        exit 1
    fi

    print_info "Creating database schema..."
    sqlite3 "$DB_FILE" < "$SCHEMA_FILE"
    print_success "Database initialized"
}

# Generate a salt for password hashing (pseudo-random for demo)
generate_salt() {
    echo $(date +%s | sha256sum | base64 | head -c 32)
}

# Simple password hashing (SHA256 - in production, use PBKDF2)
hash_password() {
    local password="$1"
    local salt="$2"
    echo -n "${password}${salt}" | sha256sum | awk '{print $1}'
}

# Create a user
create_user() {
    local username="$1"
    local password="$2"
    local display_name="$3"

    print_info "Creating user: $username"

    # Generate salt and hash password
    local salt=$(generate_salt)
    local password_hash=$(hash_password "$password" "$salt")
    local timestamp=$(date +%s)

    # Insert user into database
    sqlite3 "$DB_FILE" <<EOF
INSERT INTO users (username, password_hash, password_salt, display_name, created_at, is_active)
VALUES ('$username', '$password_hash', '$salt', '$display_name', $timestamp, 1);
EOF

    if [ $? -eq 0 ]; then
        print_success "User created: $username"

        # Get user ID
        local user_id=$(sqlite3 "$DB_FILE" "SELECT id FROM users WHERE username='$username';")
        echo "$user_id"
    else
        print_error "Failed to create user: $username"
        return 1
    fi
}

# Enable an app for a user
enable_app() {
    local user_id="$1"
    local app_name="$2"

    local app_id=$(sqlite3 "$DB_FILE" "SELECT id FROM apps WHERE app_name='$app_name';")

    if [ -z "$app_id" ]; then
        print_warning "App not found: $app_name"
        return 1
    fi

    local timestamp=$(date +%s)

    sqlite3 "$DB_FILE" <<EOF
INSERT OR IGNORE INTO user_apps (user_id, app_id, is_enabled, display_order, added_at)
VALUES ($user_id, $app_id, 1, (SELECT COALESCE(MAX(display_order), 0) + 1 FROM user_apps WHERE user_id=$user_id), $timestamp);
EOF

    if [ $? -eq 0 ]; then
        print_success "Enabled app: $app_name"
    else
        print_warning "Failed to enable app: $app_name"
    fi
}

# Interactive app selection
select_apps() {
    local user_id="$1"

    print_info "Select apps to enable for this user:"
    echo ""

    # Get list of apps
    local apps=$(sqlite3 -separator '|' "$DB_FILE" "SELECT id, app_name, display_name, description FROM apps WHERE is_system_app=0;")

    declare -a selected_apps

    while IFS='|' read -r app_id app_name display_name description; do
        echo -e "${YELLOW}▸ $display_name${NC} ($app_name)"
        echo "  $description"
        read -p "  Enable this app? [y/N]: " -n 1 -r
        echo

        if [[ $REPLY =~ ^[Yy]$ ]]; then
            selected_apps+=("$app_name")
            enable_app "$user_id" "$app_name"
        fi
        echo ""
    done <<< "$apps"

    # Enable settings app (system app - always enabled)
    enable_app "$user_id" "settings"

    return 0
}

# ==============================================================================
# MAIN SCRIPT
# ==============================================================================

main() {
    print_header

    # Check for sqlite3
    check_sqlite

    # Parse command line arguments
    local username=""
    local password=""
    local auto_apps=false

    while [[ $# -gt 0 ]]; do
        case $1 in
            --user)
                username="$2"
                shift 2
                ;;
            --password)
                password="$2"
                shift 2
                ;;
            --auto-apps)
                auto_apps=true
                shift
                ;;
            *)
                print_error "Unknown option: $1"
                exit 1
                ;;
        esac
    done

    # Initialize database
    init_database

    # Interactive mode if no username provided
    if [ -z "$username" ]; then
        echo ""
        read -p "Enter username: " username
    fi

    if [ -z "$password" ]; then
        read -s -p "Enter password: " password
        echo ""
        read -s -p "Confirm password: " password_confirm
        echo ""

        if [ "$password" != "$password_confirm" ]; then
            print_error "Passwords do not match!"
            exit 1
        fi
    fi

    read -p "Enter display name (or press Enter to use username): " display_name
    display_name="${display_name:-$username}"

    echo ""
    print_info "Creating user account..."

    # Create user
    user_id=$(create_user "$username" "$password" "$display_name")

    if [ -z "$user_id" ]; then
        print_error "Failed to create user"
        exit 1
    fi

    echo ""

    # Enable apps
    if [ "$auto_apps" = true ]; then
        print_info "Auto-enabling all apps..."
        local all_apps=$(sqlite3 "$DB_FILE" "SELECT app_name FROM apps WHERE is_system_app=0;")
        while read -r app_name; do
            enable_app "$user_id" "$app_name"
        done <<< "$all_apps"
        enable_app "$user_id" "settings"
    else
        select_apps "$user_id"
    fi

    echo ""
    print_success "═══════════════════════════════════════════"
    print_success "User setup complete!"
    print_success "═══════════════════════════════════════════"
    print_info "Username: $username"
    print_info "User ID: $user_id"
    print_info "Database: $DB_FILE"
    echo ""

    # Prompt for app-specific credentials
    print_info "You can now configure app credentials using:"
    print_info "  ./scripts/seed-spotify-app.sh --user-id $user_id"
    print_info "  ./scripts/seed-slack-app.sh --user-id $user_id"
    print_info "  ./scripts/seed-homeassistant-app.sh --user-id $user_id"
    echo ""

    read -p "Do you want to configure app credentials now? [y/N]: " -n 1 -r
    echo ""

    if [[ $REPLY =~ ^[Yy]$ ]]; then
        # Check which apps are enabled
        local enabled_apps=$(sqlite3 "$DB_FILE" "SELECT a.app_name FROM user_apps ua JOIN apps a ON ua.app_id=a.id WHERE ua.user_id=$user_id AND ua.is_enabled=1;")

        while read -r app_name; do
            if [ -f "$SCRIPTS_DIR/seed-${app_name}-app.sh" ]; then
                echo ""
                print_info "Configuring $app_name..."
                bash "$SCRIPTS_DIR/seed-${app_name}-app.sh" --user-id "$user_id"
            fi
        done <<< "$enabled_apps"
    fi

    echo ""
    print_success "All done! Database is ready for use."
}

# Run main function
main "$@"
