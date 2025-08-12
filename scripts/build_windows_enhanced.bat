@echo off
setlocal enabledelayedexpansion

echo ========================================
echo anyClick Windows Build Script
echo ========================================

REM Set root directory
set ROOT_DIR=%~dp0..\
cd /d "%ROOT_DIR%"

REM Check for required tools
echo Checking prerequisites...

REM Check for Visual Studio
where cl >nul 2>&1
if %ERRORLEVEL% neq 0 (
    echo ERROR: Visual Studio compiler (cl.exe) not found in PATH
    echo Please run this script from a Visual Studio Developer Command Prompt
    echo Or run: "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
    pause
    exit /b 1
)

REM Check for CMake
where cmake >nul 2>&1
if %ERRORLEVEL% neq 0 (
    echo ERROR: CMake not found in PATH
    echo Please install CMake and add it to PATH
    pause
    exit /b 1
)

REM Check for Qt installation
if "%QT_DIR%"=="" (
    echo ERROR: QT_DIR environment variable not set
    echo Please set QT_DIR to your Qt 6 MSVC installation
    echo Example: set QT_DIR=C:\Qt\6.6.3\msvc2022_64
    echo.
    echo Common Qt installation paths:
    echo - C:\Qt\6.6.3\msvc2022_64
    echo - C:\Qt\6.5.3\msvc2022_64
    echo - C:\Qt\6.4.3\msvc2022_64
    pause
    exit /b 1
)

if not exist "%QT_DIR%\bin\qmake.exe" (
    echo ERROR: Qt installation not found at %QT_DIR%
    echo Please verify your Qt installation path
    pause
    exit /b 1
)

echo ✓ Visual Studio compiler found
echo ✓ CMake found
echo ✓ Qt installation found at: %QT_DIR%

REM Check for OpenSSL
set OPENSSL_DIR=C:\Program Files\OpenSSL-Win64
if not exist "%OPENSSL_DIR%\bin\libssl-3-x64.dll" (
    echo WARNING: OpenSSL not found at %OPENSSL_DIR%
    echo The build will continue but you may need to install OpenSSL separately
    echo Download from: https://slproweb.com/products/Win32OpenSSL.html
    echo.
    set OPENSSL_DIR=
) else (
    echo ✓ OpenSSL found at: %OPENSSL_DIR%
)

REM Clean previous build
if exist "build" (
    echo Cleaning previous build...
    rmdir /s /q "build"
)

echo.
echo ========================================
echo Building anyClick for Windows
echo ========================================

REM Configure with CMake
echo Configuring with CMake...
cmake -S . -B build ^
    -DCMAKE_BUILD_TYPE=Release ^
    -DCMAKE_PREFIX_PATH="%QT_DIR%" ^
    -DCMAKE_GENERATOR="Visual Studio 17 2022" ^
    -DCMAKE_GENERATOR_PLATFORM=x64

if %ERRORLEVEL% neq 0 (
    echo ERROR: CMake configuration failed
    pause
    exit /b 1
)

REM Build the project
echo Building project...
cmake --build build --config Release --parallel

if %ERRORLEVEL% neq 0 (
    echo ERROR: Build failed
    pause
    exit /b 1
)

echo.
echo ========================================
echo Build completed successfully!
echo ========================================

REM Check if executable was created
set EXE=build\src\ui\qt\anyclick_gui.exe
if exist "%EXE%" (
    echo ✓ Executable created: %EXE%
    echo.
    echo Next steps:
    echo 1. Package the application: scripts\package_windows_portable.bat
    echo 2. Test the application: %EXE%
    echo.
    echo Note: Make sure QT_DIR is set before running the packaging script
) else (
    echo ERROR: Executable not found at expected location
    echo Build may have failed or output location is different
)

pause
