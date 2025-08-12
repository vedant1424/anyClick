# anyClick Windows Build Script (PowerShell)
# Run this script from PowerShell with administrator privileges

param(
    [string]$QtDir = $env:QT_DIR,
    [string]$BuildType = "Release",
    [switch]$Clean,
    [switch]$Help
)

if ($Help) {
    Write-Host @"
anyClick Windows Build Script (PowerShell)

Usage: .\build_windows.ps1 [Options]

Options:
    -QtDir <path>        Qt installation directory (default: %QT_DIR%)
    -BuildType <type>    Build type: Debug, Release, RelWithDebInfo (default: Release)
    -Clean               Clean previous build before building
    -Help                Show this help message

Examples:
    .\build_windows.ps1
    .\build_windows.ps1 -QtDir "C:\Qt\6.6.3\msvc2022_64"
    .\build_windows.ps1 -BuildType Debug -Clean

"@
    exit 0
}

Write-Host "========================================" -ForegroundColor Green
Write-Host "anyClick Windows Build Script (PowerShell)" -ForegroundColor Green
Write-Host "========================================" -ForegroundColor Green

# Set root directory
$RootDir = Split-Path -Parent $PSScriptRoot
Set-Location $RootDir

# Check for required tools
Write-Host "Checking prerequisites..." -ForegroundColor Yellow

# Check for Visual Studio
try {
    $clPath = Get-Command cl -ErrorAction Stop
    Write-Host "✓ Visual Studio compiler found: $($clPath.Source)" -ForegroundColor Green
} catch {
    Write-Host "ERROR: Visual Studio compiler (cl.exe) not found in PATH" -ForegroundColor Red
    Write-Host "Please run this script from a Visual Studio Developer Command Prompt" -ForegroundColor Red
    Write-Host "Or run: 'C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat'" -ForegroundColor Red
    Read-Host "Press Enter to exit"
    exit 1
}

# Check for CMake
try {
    $cmakePath = Get-Command cmake -ErrorAction Stop
    Write-Host "✓ CMake found: $($cmakePath.Source)" -ForegroundColor Green
} catch {
    Write-Host "ERROR: CMake not found in PATH" -ForegroundColor Red
    Write-Host "Please install CMake and add it to PATH" -ForegroundColor Red
    Read-Host "Press Enter to exit"
    exit 1
}

# Check for Qt installation
if (-not $QtDir) {
    Write-Host "ERROR: QT_DIR environment variable not set" -ForegroundColor Red
    Write-Host "Please set QT_DIR to your Qt 6 MSVC installation" -ForegroundColor Red
    Write-Host "Example: `$env:QT_DIR = 'C:\Qt\6.6.3\msvc2022_64'" -ForegroundColor Red
    Write-Host ""
    Write-Host "Common Qt installation paths:" -ForegroundColor Yellow
    Write-Host "- C:\Qt\6.6.3\msvc2022_64" -ForegroundColor Yellow
    Write-Host "- C:\Qt\6.5.3\msvc2022_64" -ForegroundColor Yellow
    Write-Host "- C:\Qt\6.4.3\msvc2022_64" -ForegroundColor Yellow
    Read-Host "Press Enter to exit"
    exit 1
}

if (-not (Test-Path "$QtDir\bin\qmake.exe")) {
    Write-Host "ERROR: Qt installation not found at $QtDir" -ForegroundColor Red
    Write-Host "Please verify your Qt installation path" -ForegroundColor Red
    Read-Host "Press Enter to exit"
    exit 1
}

Write-Host "✓ Qt installation found at: $QtDir" -ForegroundColor Green

# Check for OpenSSL
$OpenSSLDir = "C:\Program Files\OpenSSL-Win64"
if (Test-Path "$OpenSSLDir\bin\libssl-3-x64.dll") {
    Write-Host "✓ OpenSSL found at: $OpenSSLDir" -ForegroundColor Green
} else {
    Write-Host "WARNING: OpenSSL not found at $OpenSSLDir" -ForegroundColor Yellow
    Write-Host "The build will continue but you may need to install OpenSSL separately" -ForegroundColor Yellow
    Write-Host "Download from: https://slproweb.com/products/Win32OpenSSL.html" -ForegroundColor Yellow
    $OpenSSLDir = $null
}

# Clean previous build if requested
if ($Clean -and (Test-Path "build")) {
    Write-Host "Cleaning previous build..." -ForegroundColor Yellow
    Remove-Item -Recurse -Force "build"
}

Write-Host ""
Write-Host "========================================" -ForegroundColor Green
Write-Host "Building anyClick for Windows" -ForegroundColor Green
Write-Host "========================================" -ForegroundColor Green

# Configure with CMake
Write-Host "Configuring with CMake..." -ForegroundColor Yellow
$cmakeArgs = @(
    "-S", ".",
    "-B", "build",
    "-DCMAKE_BUILD_TYPE=$BuildType",
    "-DCMAKE_PREFIX_PATH=`"$QtDir`"",
    "-DCMAKE_GENERATOR=`"Visual Studio 17 2022`"",
    "-DCMAKE_GENERATOR_PLATFORM=x64"
)

$cmakeResult = & cmake @cmakeArgs
if ($LASTEXITCODE -ne 0) {
    Write-Host "ERROR: CMake configuration failed" -ForegroundColor Red
    Read-Host "Press Enter to exit"
    exit 1
}

# Build the project
Write-Host "Building project..." -ForegroundColor Yellow
$buildArgs = @(
    "--build", "build",
    "--config", $BuildType,
    "--parallel"
)

$buildResult = & cmake @buildArgs
if ($LASTEXITCODE -ne 0) {
    Write-Host "ERROR: Build failed" -ForegroundColor Red
    Read-Host "Press Enter to exit"
    exit 1
}

Write-Host ""
Write-Host "========================================" -ForegroundColor Green
Write-Host "Build completed successfully!" -ForegroundColor Green
Write-Host "========================================" -ForegroundColor Green

# Check if executable was created
$exePath = "build\src\ui\qt\anyclick_gui.exe"
if (Test-Path $exePath) {
    Write-Host "✓ Executable created: $exePath" -ForegroundColor Green
    Write-Host ""
    Write-Host "Next steps:" -ForegroundColor Yellow
    Write-Host "1. Package the application: scripts\package_windows_portable.bat" -ForegroundColor Yellow
    Write-Host "2. Test the application: $exePath" -ForegroundColor Yellow
    Write-Host ""
    Write-Host "Note: Make sure QT_DIR is set before running the packaging script" -ForegroundColor Yellow
} else {
    Write-Host "ERROR: Executable not found at expected location" -ForegroundColor Red
    Write-Host "Build may have failed or output location is different" -ForegroundColor Red
}

Read-Host "Press Enter to exit"
