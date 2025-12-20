#!/bin/bash

#
# create-asset-directories.sh
# Creates the required directory structure for assets
#

echo "Creating asset directory structure..."

# Navigate to project root (assuming script is in scripts/)
cd "$(dirname "$0")/.." || exit 1

# Create asset directories
mkdir -p data/assets/icons/apps
mkdir -p data/assets/icons/actions
mkdir -p data/assets/images/user

echo "✓ Created: data/assets/icons/apps/"
echo "✓ Created: data/assets/icons/actions/"
echo "✓ Created: data/assets/images/user/"

# Create placeholder .gitkeep files to preserve empty directories
touch data/assets/icons/apps/.gitkeep
touch data/assets/icons/actions/.gitkeep
touch data/assets/images/user/.gitkeep

echo ""
echo "Directory structure created successfully!"
echo ""
echo "Next steps:"
echo "1. Add SVG icons to data/assets/icons/apps/ (7 app icons required)"
echo "2. Add SVG icons to data/assets/icons/actions/ (35 action icons recommended)"
echo "3. Add JPG profile pictures to data/assets/images/user/"
echo "4. Upload the entire assets/ folder to your SD card"
echo ""
echo "See data/assets/README.md for details on required assets."
