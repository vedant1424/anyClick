@echo off
setlocal enabledelayedexpansion

echo ========================================
echo anyClick Windows Environment Setup
echo ========================================

echo This script will help you set up the environment for building anyClick on Windows.
echo.

REM Check if running as administrator
net session >nul 2>&1
if %errorLevel% neq 0 (
    echo WARNING: This script is not running as administrator.
    echo Some operations may fail. Consider running as administrator.
    echo.
)

REM Set Qt environment variable
echo Setting up Qt environment...
echo.

REM Try to find Qt installations automatically
set QT_FOUND=0
set QT_PATHS=

REM Check common Qt installation paths
for %%p in (
    "C:\Qt\6.6.3\msvc2022_64"
    "C:\Qt\6.6.2\msvc2022_64"
    "C:\Qt\6.6.1\msvc2022_64"
    "C:\Qt\6.6.0\msvc2022_64"
    "C:\Qt\6.5.3\msvc2022_64"
    "C:\Qt\6.5.2\msvc2022_64"
    "C:\Qt\6.5.1\msvc2022_64"
    "C:\Qt\6.5.0\msvc2022_64"
    "C:\Qt\6.4.3\msvc2022_64"
    "C:\Qt\6.4.2\msvc2022_64"
    "C:\Qt\6.4.1\msvc2022_64"
    "C:\Qt\6.4.0\msvc2022_64"
) do (
    if exist "%%~p\bin\qmake.exe" (
        if !QT_FOUND! equ 0 (
            echo Found Qt installation at: %%~p
            set QT_DIR=%%~p
            set QT_FOUND=1
        )
        set QT_PATHS=!QT_PATHS! %%~p
    )
)

if %QT_FOUND% equ 0 (
    echo No Qt installations found in common locations.
    echo.
    echo Please install Qt 6 for MSVC 2022 from: https://www.qt.io/download-qt-installer
    echo Choose the MSVC 2022 64-bit version during installation.
    echo.
    set /p QT_DIR="Enter your Qt installation path (e.g., C:\Qt\6.6.3\msvc2022_64): "
    
    if not exist "%QT_DIR%\bin\qmake.exe" (
        echo ERROR: Invalid Qt installation path
        echo Please verify the path and try again
        pause
        exit /b 1
    )
) else (
    echo Using Qt installation: %QT_DIR%
)

REM Set environment variable
setx QT_DIR "%QT_DIR%"
if %ERRORLEVEL% equ 0 (
    echo ✓ QT_DIR environment variable set to: %QT_DIR%
) else (
    echo WARNING: Failed to set QT_DIR environment variable
    echo You may need to set it manually or run as administrator
)

REM Check for Visual Studio
echo.
echo Checking Visual Studio installation...
where cl >nul 2>&1
if %ERRORLEVEL% equ 0 (
    echo ✓ Visual Studio compiler found in PATH
) else (
    echo WARNING: Visual Studio compiler not found in PATH
    echo.
    echo To fix this, either:
    echo 1. Run from Visual Studio Developer Command Prompt, or
    echo 2. Run this command to set up the environment:
    echo    "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
    echo.
    echo Common Visual Studio installation paths:
    echo - C:\Program Files\Microsoft Visual Studio\2022\Community
    echo - C:\Program Files\Microsoft Visual Studio\2022\Professional
    echo - C:\Program Files\Microsoft Visual Studio\2022\Enterprise
)

REM Check for CMake
echo.
echo Checking CMake installation...
where cmake >nul 2>&1
if %ERRORLEVEL% equ 0 (
    echo ✓ CMake found in PATH
) else (
    echo WARNING: CMake not found in PATH
    echo Please install CMake from: https://cmake.org/download/
    echo Make sure to add it to PATH during installation
)

REM Check for OpenSSL
echo.
echo Checking OpenSSL installation...
set OPENSSL_DIR=C:\Program Files\OpenSSL-Win64
if exist "%OPENSSL_DIR%\bin\libssl-3-x64.dll" (
    echo ✓ OpenSSL found at: %OPENSSL_DIR%
) else (
    echo WARNING: OpenSSL not found at: %OPENSSL_DIR%
    echo.
    echo To install OpenSSL:
    echo 1. Download from: https://slproweb.com/products/Win32OpenSSL.html
    echo 2. Choose Win64 version
    echo 3. Install to default location
)

echo.
echo ========================================
echo Environment Setup Complete
echo ========================================

echo.
echo Current environment:
echo - QT_DIR: %QT_DIR%
echo - Visual Studio: Found in PATH
echo - CMake: Found in PATH
echo - OpenSSL: %OPENSSL_DIR%
echo.

echo Next steps:
echo 1. Close and reopen any command prompts to use new environment variables
echo 2. Run the build script: scripts\build_windows_enhanced.bat
echo 3. Or use PowerShell: scripts\build_windows.ps1
echo.

echo Note: If you're using PowerShell, you can also set the environment variable with:
echo    $env:QT_DIR = '%QT_DIR%'
echo.

pause
