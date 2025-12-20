@echo off
REM
REM create-asset-directories.bat
REM Creates the required directory structure for assets (Windows)
REM

echo Creating asset directory structure...

REM Navigate to project root (assuming script is in scripts/)
cd /d "%~dp0.."

REM Create asset directories
if not exist "data\assets\icons\apps" mkdir "data\assets\icons\apps"
if not exist "data\assets\icons\actions" mkdir "data\assets\icons\actions"
if not exist "data\assets\images\user" mkdir "data\assets\images\user"

echo [OK] Created: data\assets\icons\apps\
echo [OK] Created: data\assets\icons\actions\
echo [OK] Created: data\assets\images\user\

REM Create placeholder .gitkeep files
type nul > "data\assets\icons\apps\.gitkeep"
type nul > "data\assets\icons\actions\.gitkeep"
type nul > "data\assets\images\user\.gitkeep"

echo.
echo Directory structure created successfully!
echo.
echo Next steps:
echo 1. Add SVG icons to data\assets\icons\apps\ (7 app icons required)
echo 2. Add SVG icons to data\assets\icons\actions\ (35 action icons recommended)
echo 3. Add JPG profile pictures to data\assets\images\user\
echo 4. Upload the entire assets\ folder to your SD card
echo.
echo See data\assets\README.md for details on required assets.
echo.
pause
