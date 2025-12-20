#!/usr/bin/env bash
#
# Home Assistant App Credential Seeding Script
# =============================================
# Seeds Home Assistant API credentials for a user from .env file
#
# Usage:
#   ./scripts/seed-homeassistant-app.sh --user-id 1
#   ./scripts/seed-homeassistant-app.sh --user-id 1 --url http://ha.local:8123 --token XXX

set -e

GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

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

encrypt_value() {
    echo "$1" | base64
}

generate_iv() {
    openssl rand -hex 16 2>/dev/null || echo "abcdef0123456789abcdef0123456789"
}

add_credential() {
    local user_id="$1"
    local app_name="$2"
    local cred_type="$3"
    local cred_key="$4"
    local cred_value="$5"

    local app_id=$(sqlite3 "$DB_FILE" "SELECT id FROM apps WHERE app_name='$app_name';")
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
    fi
}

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
    echo -e "${BLUE}║       Home Assistant App Credential Seeding               ║${NC}"
    echo -e "${BLUE}╚════════════════════════════════════════════════════════════╝${NC}"
    echo ""

    # Load .env file first
    load_env

    local user_id=""
    local ha_url="${HOME_ASSISTANT_URL:-}"
    local access_token="${HOME_ASSISTANT_TOKEN:-}"

    while [[ $# -gt 0 ]]; do
        case $1 in
            --user-id) user_id="$2"; shift 2 ;;
            --url) ha_url="$2"; shift 2 ;;
            --token) access_token="$2"; shift 2 ;;
            *) print_error "Unknown option: $1"; exit 1 ;;
        esac
    done

    if [ -z "$user_id" ]; then
        read -p "Enter user ID: " user_id
    fi

    local username=$(sqlite3 "$DB_FILE" "SELECT username FROM users WHERE id=$user_id;")
    if [ -z "$username" ]; then
        print_error "User ID $user_id not found!"
        exit 1
    fi

    print_info "Configuring Home Assistant for user: $username (ID: $user_id)"
    echo ""

    # Check if we have values from .env
    if [ -n "$ha_url" ] && [ -n "$access_token" ]; then
        print_success "Using credentials from .env file"
    else
        print_info "Home Assistant Setup:"
        print_info "1. Open your Home Assistant instance"
        print_info "2. Go to Profile > Security"
        print_info "3. Create a Long-Lived Access Token"
        print_info "4. Add to .env file: HOME_ASSISTANT_URL and HOME_ASSISTANT_TOKEN"
        echo ""

        if [ -z "$ha_url" ]; then
            read -p "Enter Home Assistant URL (e.g., http://homeassistant.local:8123): " ha_url
        fi

        if [ -z "$access_token" ]; then
            read -sp "Enter Long-Lived Access Token: " access_token
            echo ""
        fi
    fi

    # Validate URL format
    if [[ ! "$ha_url" =~ ^https?:// ]]; then
        print_warning "URL should start with http:// or https://"
        ha_url="http://$ha_url"
        print_info "Using: $ha_url"
    fi

    # Remove trailing slash
    ha_url="${ha_url%/}"

    # Optional: Test connection
    echo ""
    print_info "Testing connection..."

    if command -v curl &> /dev/null; then
        local test_response=$(curl -s -o /dev/null -w "%{http_code}" \
            -H "Authorization: Bearer $access_token" \
            -H "Content-Type: application/json" \
            "$ha_url/api/" 2>/dev/null || echo "000")

        if [ "$test_response" = "200" ]; then
            print_success "Connection test successful!"
        else
            print_warning "Connection test failed (HTTP $test_response)"
            print_warning "Credentials will be saved anyway. Please verify manually."
        fi
    else
        print_warning "curl not found - skipping connection test"
    fi

    echo ""
    print_info "Storing credentials..."

    add_credential "$user_id" "home_assistant" "api_token" "access_token" "$access_token"

    # Add config
    add_config "$user_id" "home_assistant" "server_url" "$ha_url"
    add_config "$user_id" "home_assistant" "auto_refresh" "true"
    add_config "$user_id" "home_assistant" "poll_interval" "10"
    add_config "$user_id" "home_assistant" "show_unavailable_devices" "false"

    echo ""
    print_success "═══════════════════════════════════════════"
    print_success "Home Assistant credentials configured!"
    print_success "═══════════════════════════════════════════"
    print_info "Server URL: $ha_url"

    echo ""
    print_info "The device will now be able to:"
    print_info "  • Discover devices"
    print_info "  • Control lights, switches, and more"
    print_info "  • Receive state updates"
}

main "$@"
