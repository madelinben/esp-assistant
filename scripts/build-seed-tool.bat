@echo off
REM Build script for seed-database tool (Windows)

echo ============================================
echo Building ESP32 Assistant Database Seed Tool
echo ============================================
echo.

REM Check if g++ is available
where g++ >nul 2>nul
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] g++ not found!
    echo.
    echo Please install one of:
    echo   - MinGW-w64: https://www.mingw-w64.org/
    echo   - MSYS2: https://www.msys2.org/
    echo   - Visual Studio with C++ tools
    echo.
    pause
    exit /b 1
)

REM Check if sqlite3 library is available
where sqlite3.dll >nul 2>nul
if %ERRORLEVEL% NEQ 0 (
    echo [WARNING] sqlite3.dll not found in PATH
    echo You may need to install SQLite3 development libraries
    echo.
)

echo Compiling seed-database.cpp...
g++ -o seed-database.exe tools/seed-database.cpp -lsqlite3 -static-libgcc -static-libstdc++

if %ERRORLEVEL% EQU 0 (
    echo.
    echo [SUCCESS] Build complete!
    echo.
    echo Executable: seed-database.exe
    echo.
    echo Usage examples:
    echo   seed-database.exe --init
    echo   seed-database.exe --user admin --password SecurePass123
    echo   seed-database.exe --list-users
    echo   seed-database.exe --help
    echo.
) else (
    echo.
    echo [ERROR] Compilation failed!
    echo.
    echo Common issues:
    echo   1. Missing SQLite3 development libraries
    echo      Download from: https://www.sqlite.org/download.html
    echo      Look for "sqlite-amalgamation" package
    echo.
    echo   2. Compiler not in PATH
    echo      Add MinGW/MSYS2 bin directory to PATH
    echo.
    pause
    exit /b 1
)

pause
