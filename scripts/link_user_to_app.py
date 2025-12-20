#!/usr/bin/env python3
"""Link User to App in ESP32 Assistant Database"""

import sqlite3
import sys
import time

def link_user_to_app(db_path, user_id, app_name, display_order=0):
    """Link a user to an app"""
    try:
        conn = sqlite3.connect(db_path)
        cursor = conn.cursor()

        # Get app_id
        cursor.execute("SELECT id, display_name FROM apps WHERE app_name = ?", (app_name,))
        app = cursor.fetchone()

        if not app:
            print(f"✖ App not found: {app_name}")
            print("ℹ Available apps: spotify, slack, home_assistant, weather, calendar, settings")
            return False

        app_id, display_name = app
        print(f"ℹ Linking User ID {user_id} to {display_name} (ID: {app_id})...")

        # Check if link exists
        cursor.execute(
            "SELECT id, is_enabled FROM user_apps WHERE user_id = ? AND app_id = ?",
            (user_id, app_id)
        )
        existing = cursor.fetchone()

        if existing:
            link_id, is_enabled = existing
            if is_enabled == 1:
                print(f"ℹ Link already exists and is enabled")
                return True

            # Re-enable existing link
            print("ℹ Re-enabling existing link...")
            cursor.execute(
                "UPDATE user_apps SET is_enabled = 1, display_order = ? WHERE id = ?",
                (display_order, link_id)
            )
        else:
            # Create new link
            timestamp = int(time.time())
            cursor.execute(
                "INSERT INTO user_apps (user_id, app_id, is_enabled, display_order, added_at) VALUES (?, ?, 1, ?, ?)",
                (user_id, app_id, display_order, timestamp)
            )

        conn.commit()
        print(f"✔ User linked to {display_name}!")

        # Show all user's apps
        print("\nℹ User's enabled apps:")
        cursor.execute("""
            SELECT a.display_name, ua.display_order
            FROM user_apps ua
            JOIN apps a ON ua.app_id = a.id
            WHERE ua.user_id = ? AND ua.is_enabled = 1
            ORDER BY ua.display_order
        """, (user_id,))

        for app_name, order in cursor.fetchall():
            print(f"  • {app_name} (order: {order})")

        conn.close()
        return True

    except Exception as e:
        print(f"✖ Error: {e}")
        return False

if __name__ == "__main__":
    if len(sys.argv) < 3:
        print("Usage: python link_user_to_app.py <user_id> <app_name> [display_order]")
        print("Example: python link_user_to_app.py 1 spotify 1")
        sys.exit(1)

    db_path = "data/database/esp-assistant.db"
    user_id = int(sys.argv[1])
    app_name = sys.argv[2]
    display_order = int(sys.argv[3]) if len(sys.argv) > 3 else 0

    success = link_user_to_app(db_path, user_id, app_name, display_order)
    sys.exit(0 if success else 1)
