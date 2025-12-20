#!/usr/bin/env python3
"""
Flash Waveshare ESP32-S3-Touch-LCD-1.85C Factory Firmware
This restores the official bootloader and partition table before flashing custom code.
"""

import subprocess
import sys
import os
from pathlib import Path

# Paths
SCRIPT_DIR = Path(__file__).parent
PROJECT_ROOT = SCRIPT_DIR.parent
FACTORY_FW = PROJECT_ROOT / "demo" / "ESP32-S3-Touch-LCD-1.85C-Demo" / "Firmware" / "Factory firmware" / "ESP32-S3-Touch-LCD-1.85C.bin"
PORT = "COM3"
BAUD = 921600

def run_cmd(cmd, description=""):
    """Run a command and handle errors"""
    if description:
        print(f"\n{'='*80}")
        print(f"Step: {description}")
        print(f"{'='*80}")
        print(f"Command: {' '.join(cmd)}\n")

    try:
        result = subprocess.run(cmd, check=True, capture_output=False)
        return result.returncode == 0
    except subprocess.CalledProcessError as e:
        print(f"❌ Command failed: {e}")
        return False

def main():
    print("\n" + "="*80)
    print("🔧 WAVESHARE ESP32-S3-Touch-LCD-1.85C FIRMWARE RECOVERY")
    print("="*80)

    # Check factory firmware exists
    if not FACTORY_FW.exists():
        print(f"❌ Factory firmware not found at: {FACTORY_FW}")
        print(f"   Please ensure demo/ folder is present")
        sys.exit(1)

    print(f"\n✅ Factory firmware found: {FACTORY_FW}")
    print(f"   Size: {FACTORY_FW.stat().st_size} bytes")

    # Flash factory firmware
    print("\n" + "!"*80)
    print("STEP 1: Flash Factory Firmware (Bootloader + Partition Table)")
    print("!"*80)
    print(f"This will restore the official bootloader to address 0x00")
    print(f"Port: {PORT}")
    print(f"Baud: {BAUD}")
    print(f"File: {FACTORY_FW}")

    input("\n⚠️  Press ENTER to continue, or Ctrl+C to cancel...")

    cmd = [
        sys.executable, "-m", "esptool",
        "--chip", "esp32s3",
        "--port", PORT,
        "--baud", str(BAUD),
        "--before", "default_reset",
        "--after", "hard_reset",
        "write_flash",
        "--compress",
        "0x0", str(FACTORY_FW)
    ]

    if not run_cmd(cmd, "Flashing factory firmware to device"):
        print("\n❌ Factory firmware flash failed!")
        sys.exit(1)

    print("\n✅ Factory firmware flashed successfully!")
    print("   The device should now boot with the official bootloader.")
    print("\nNEXT STEP:")
    print("   Run: python -m platformio run --target upload")
    print("   This will compile and flash your custom application.")

if __name__ == "__main__":
    main()

