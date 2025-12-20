#!/usr/bin/env python3
"""Add PIN columns to existing database if they don't exist."""

import sqlite3
import sys
import os

# Database path
DB_PATH = os.path.join(os.path.dirname(os.path.dirname(__file__)), 
                       'data', 'database', 'esp-assistant.db')

def migrate():
    print(f"Opening database: {DB_PATH}")
    
    try:
        conn = sqlite3.connect(DB_PATH)
        cursor = conn.cursor()
        
        # Check if columns exist
        cursor.execute("PRAGMA table_info(users)")
        columns = [row[1] for row in cursor.fetchall()]
        
        if 'pin_hash' not in columns:
            print("Adding pin_hash column...")
            cursor.execute("ALTER TABLE users ADD COLUMN pin_hash TEXT")
            print("[OK] pin_hash column added")
        else:
            print("[OK] pin_hash column already exists")
            
        if 'pin_salt' not in columns:
            print("Adding pin_salt column...")
            cursor.execute("ALTER TABLE users ADD COLUMN pin_salt TEXT")
            print("[OK] pin_salt column added")
        else:
            print("[OK] pin_salt column already exists")
        
        conn.commit()
        conn.close()
        print("\n[OK] Migration complete!")
        return True
        
    except Exception as e:
        print(f"[ERROR] {e}", file=sys.stderr)
        return False

if __name__ == "__main__":
    success = migrate()
    sys.exit(0 if success else 1)

