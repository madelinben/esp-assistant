#!/usr/bin/env bash
#
# Slack App Credential Seeding Script
# ====================================
# Seeds Slack API credentials for a user from .env file
#
# Usage:
#   ./scripts/seed-slack-app.sh --user-id 1
#   ./scripts/seed-slack-app.sh --user-id 1 --bot-token xoxb-XXX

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
    openssl rand -hex 16 2>/dev/null || echo "fedcba9876543210fedcba9876543210"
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
    echo -e "${BLUE}║            Slack App Credential Seeding                    ║${NC}"
    echo -e "${BLUE}╚════════════════════════════════════════════════════════════╝${NC}"
    echo ""

    # Load .env file first
    load_env

    local user_id=""
    local bot_token="${SLACK_BOT_TOKEN:-}"
    local user_token="${SLACK_USER_TOKEN:-}"
    local app_token="${SLACK_APP_TOKEN:-}"
    local signing_secret="${SLACK_SIGNING_SECRET:-}"

    while [[ $# -gt 0 ]]; do
        case $1 in
            --user-id) user_id="$2"; shift 2 ;;
            --bot-token) bot_token="$2"; shift 2 ;;
            --user-token) user_token="$2"; shift 2 ;;
            --app-token) app_token="$2"; shift 2 ;;
            --signing-secret) signing_secret="$2"; shift 2 ;;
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

    print_info "Configuring Slack for user: $username (ID: $user_id)"
    echo ""

    # Check if we have values from .env
    if [ -n "$bot_token" ]; then
        print_success "Using credentials from .env file"
    else
        print_info "Slack API Setup:"
        print_info "1. Go to https://api.slack.com/apps"
        print_info "2. Create a new app (from scratch)"
        print_info "3. Add Bot Token Scopes and install to workspace"
        print_info "4. Add tokens to .env file: SLACK_BOT_TOKEN, etc."
        echo ""

        read -sp "Enter Bot User OAuth Token (xoxb-...): " bot_token
        echo ""
    fi

    echo ""
    print_info "Storing credentials..."

    if [ -n "$bot_token" ]; then
        add_credential "$user_id" "slack" "api_token" "bot_token" "$bot_token"
    fi

    if [ -n "$user_token" ]; then
        add_credential "$user_id" "slack" "api_token" "user_token" "$user_token"
    fi

    if [ -n "$app_token" ]; then
        add_credential "$user_id" "slack" "api_token" "app_token" "$app_token"
    fi

    if [ -n "$signing_secret" ]; then
        add_credential "$user_id" "slack" "api_key" "signing_secret" "$signing_secret"
    fi

    # Add default config
    add_config "$user_id" "slack" "notification_sound" "true"
    add_config "$user_id" "slack" "show_mentions_only" "false"
    add_config "$user_id" "slack" "max_notifications" "20"
    add_config "$user_id" "slack" "poll_interval" "30"

    echo ""
    print_success "═══════════════════════════════════════════"
    print_success "Slack credentials configured!"
    print_success "═══════════════════════════════════════════"
}

main "$@"
