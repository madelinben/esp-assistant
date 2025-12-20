#!/usr/bin/env bash
#
# Spotify App Credential Seeding Script
# ======================================
# Seeds Spotify API credentials for a user from .env file
#
# Usage:
#   ./scripts/seed-spotify-app.sh --user-id 1
#   ./scripts/seed-spotify-app.sh --user-id 1 --client-id XXX --client-secret YYY

set -e

# Colors
GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

# Script directory
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"
DB_FILE="$PROJECT_DIR/data/database/esp-assistant.db"
ENV_FILE="$PROJECT_DIR/.env"

print_success() { echo -e "${GREEN}✔ $1${NC}"; }
print_error() { echo -e "${RED}✖ $1${NC}"; }
print_warning() { echo -e "${YELLOW}⚠ $1${NC}"; }
print_info() { echo -e "${BLUE}ℹ $1${NC}"; }

# Load .env file
load_env() {
    if [ -f "$ENV_FILE" ]; then
        print_info "Loading configuration from .env..."
        set -a
        source "$ENV_FILE"
        set +a
    fi
}

# Simple encryption (XOR with key - in production, use AES-256)
# NOTE: This is a placeholder. The ESP32 will use proper AES-256-CBC encryption
encrypt_value() {
    local value="$1"
    # Base64 encode for now (NOT secure - just for testing)
    echo "$value" | base64
}

# Generate a random IV (16 bytes hex)
generate_iv() {
    openssl rand -hex 16 2>/dev/null || echo "0123456789abcdef0123456789abcdef"
}

# Add credential to database
add_credential() {
    local user_id="$1"
    local app_name="$2"
    local cred_type="$3"
    local cred_key="$4"
    local cred_value="$5"

    # Get app ID
    local app_id=$(sqlite3 "$DB_FILE" "SELECT id FROM apps WHERE app_name='$app_name';")

    if [ -z "$app_id" ]; then
        print_error "App not found: $app_name"
        return 1
    fi

    # Encrypt value (placeholder encryption)
    local encrypted_value=$(encrypt_value "$cred_value")
    local iv=$(generate_iv)
    local timestamp=$(date +%s)

    sqlite3 "$DB_FILE" <<EOF
INSERT OR REPLACE INTO app_credentials
    (user_id, app_id, credential_type, credential_key, credential_value, encryption_iv, created_at, updated_at)
VALUES
    ($user_id, $app_id, '$cred_type', '$cred_key', '$encrypted_value', '$iv', $timestamp, $timestamp);
EOF

    if [ $? -eq 0 ]; then
        print_success "Added $cred_key for $app_name"
    else
        print_error "Failed to add $cred_key"
        return 1
    fi
}

# Add config value
add_config() {
    local user_id="$1"
    local app_name="$2"
    local config_key="$3"
    local config_value="$4"

    local app_id=$(sqlite3 "$DB_FILE" "SELECT id FROM apps WHERE app_name='$app_name';")
    local timestamp=$(date +%s)

    sqlite3 "$DB_FILE" <<EOF
INSERT OR REPLACE INTO app_config
    (user_id, app_id, config_key, config_value, created_at, updated_at)
VALUES
    ($user_id, $app_id, '$config_key', '$config_value', $timestamp, $timestamp);
EOF

    if [ $? -eq 0 ]; then
        print_success "Added config: $config_key"
    fi
}

main() {
    echo -e "${BLUE}╔════════════════════════════════════════════════════════════╗${NC}"
    echo -e "${BLUE}║          Spotify App Credential Seeding                    ║${NC}"
    echo -e "${BLUE}╚════════════════════════════════════════════════════════════╝${NC}"
    echo ""

    # Load .env file first
    load_env

    # Parse arguments
    local user_id=""
    local client_id="${SPOTIFY_CLIENT_ID:-}"
    local client_secret="${SPOTIFY_CLIENT_SECRET:-}"
    local access_token=""
    local refresh_token=""

    while [[ $# -gt 0 ]]; do
        case $1 in
            --user-id) user_id="$2"; shift 2 ;;
            --client-id) client_id="$2"; shift 2 ;;
            --client-secret) client_secret="$2"; shift 2 ;;
            --access-token) access_token="$2"; shift 2 ;;
            --refresh-token) refresh_token="$2"; shift 2 ;;
            *) print_error "Unknown option: $1"; exit 1 ;;
        esac
    done

    # Require user ID
    if [ -z "$user_id" ]; then
        read -p "Enter user ID: " user_id
    fi

    # Verify user exists
    local username=$(sqlite3 "$DB_FILE" "SELECT username FROM users WHERE id=$user_id;")
    if [ -z "$username" ]; then
        print_error "User ID $user_id not found!"
        exit 1
    fi

    print_info "Configuring Spotify for user: $username (ID: $user_id)"
    echo ""

    # Check if we have values from .env
    if [ -n "$client_id" ] && [ -n "$client_secret" ]; then
        print_success "Using credentials from .env file"
    else
        # Get Spotify API credentials
        print_info "Spotify API Setup:"
        print_info "1. Go to https://developer.spotify.com/dashboard"
        print_info "2. Create a new app"
        print_info "3. Get your Client ID and Client Secret"
        print_info "4. Add to .env file: SPOTIFY_CLIENT_ID and SPOTIFY_CLIENT_SECRET"
        echo ""

        if [ -z "$client_id" ]; then
            read -p "Enter Spotify Client ID: " client_id
        fi

        if [ -z "$client_secret" ]; then
            read -sp "Enter Spotify Client Secret: " client_secret
            echo ""
        fi
    fi

    # Add credentials
    echo ""
    print_info "Storing credentials..."

    add_credential "$user_id" "spotify" "api_key" "client_id" "$client_id"
    add_credential "$user_id" "spotify" "api_key" "client_secret" "$client_secret"

    if [ -n "$access_token" ]; then
        add_credential "$user_id" "spotify" "oauth_token" "access_token" "$access_token"
    fi

    if [ -n "$refresh_token" ]; then
        add_credential "$user_id" "spotify" "oauth_token" "refresh_token" "$refresh_token"
    fi

    # Add default config
    add_config "$user_id" "spotify" "auto_play" "false"
    add_config "$user_id" "spotify" "default_volume" "50"
    add_config "$user_id" "spotify" "shuffle" "false"
    add_config "$user_id" "spotify" "repeat" "off"

    echo ""
    print_success "═══════════════════════════════════════════"
    print_success "Spotify credentials configured!"
    print_success "═══════════════════════════════════════════"

    if [ -z "$access_token" ]; then
        echo ""
        print_warning "Note: You still need to complete OAuth authentication"
        print_info "The device will prompt you to authenticate on first use"
    fi
}

main "$@"
