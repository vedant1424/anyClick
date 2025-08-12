# anyClick Windows Build Guide

## Overview
This guide will walk you through building the anyClick application for Windows. The Windows build uses Visual Studio with MSVC compiler and Qt 6 for the GUI framework.

## Prerequisites

### 1. Visual Studio 2022 (Required)
- **Download**: [Visual Studio Community 2022](https://visualstudio.microsoft.com/downloads/)
- **Install**: Choose "Desktop development with C++" workload
- **Components**: Make sure to include:
  - MSVC v143 - VS 2022 C++ x64/x86 compiler
  - Windows 10/11 SDK
  - CMake tools for Visual Studio

### 2. Qt 6 for MSVC (Required)
- **Download**: [Qt 6.6.3 for MSVC 2022](https://www.qt.io/download-qt-installer)
- **Install**: Choose MSVC 2022 64-bit version
- **Path**: Note your installation path (e.g., `C:\Qt\6.6.3\msvc2022_64`)

### 3. CMake (Required)
- **Download**: [CMake 3.20+](https://cmake.org/download/)
- **Install**: Add to system PATH during installation
- **Verify**: Run `cmake --version` in command prompt

### 4. OpenSSL (Optional but Recommended)
- **Download**: [Win64 OpenSSL v3.x](https://slproweb.com/products/Win32OpenSSL.html)
- **Install**: Choose Win64 version, install to default location
- **Path**: Usually `C:\Program Files\OpenSSL-Win64`

## Environment Setup

### Set Qt Environment Variable
```cmd
set QT_DIR=C:\Qt\6.6.3\msvc2022_64
```

**Note**: Replace the path with your actual Qt installation path.

### Verify Environment
```cmd
echo %QT_DIR%
dir "%QT_DIR%\bin\qmake.exe"
```

## Build Process

### Option 1: Enhanced Build Script (Recommended)
```cmd
cd C:\path\to\anyClick
scripts\build_windows_enhanced.bat
```

This script will:
- ✅ Check all prerequisites
- ✅ Verify Visual Studio installation
- ✅ Validate Qt installation
- ✅ Clean previous builds
- ✅ Configure with CMake
- ✅ Build the project
- ✅ Provide clear error messages

### Option 2: Manual Build
```cmd
cd C:\path\to\anyClick

REM Configure
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="%QT_DIR%" -DCMAKE_GENERATOR="Visual Studio 17 2022" -DCMAKE_GENERATOR_PLATFORM=x64

REM Build
cmake --build build --config Release --parallel
```

## Packaging

After successful build, package the application:

```cmd
scripts\package_windows_portable.bat
```

This will:
- ✅ Use `windeployqt` to bundle Qt dependencies
- ✅ Copy OpenSSL DLLs (if available)
- ✅ Create a portable ZIP file
- ✅ Output: `build\anyClick-windows-portable.zip`

## Troubleshooting

### Common Issues

#### 1. "Visual Studio compiler not found"
**Solution**: Run from Visual Studio Developer Command Prompt
```cmd
"C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
```

#### 2. "Qt installation not found"
**Solution**: Set QT_DIR environment variable
```cmd
set QT_DIR=C:\Qt\6.6.3\msvc2022_64
```

#### 3. "CMake configuration failed"
**Solutions**:
- Verify Qt installation path
- Check Visual Studio installation
- Ensure Windows SDK is installed

#### 4. "Build failed"
**Solutions**:
- Check error messages in build output
- Verify all prerequisites are installed
- Try building from Visual Studio Developer Command Prompt

### Build Output Locations

- **Executable**: `build\src\ui\qt\anyclick_gui.exe`
- **Portable Package**: `build\anyClick-windows-portable.zip`
- **Build Files**: `build\` directory

## Testing

### Test the Executable
```cmd
build\src\ui\qt\anyclick_gui.exe
```

### Test the Packaged App
1. Extract `anyClick-windows-portable.zip`
2. Run `anyclick_gui.exe` from the extracted folder

## Distribution

### Portable Distribution
- Use the ZIP file created by the packaging script
- Users can extract and run without installation
- All dependencies are bundled

### Installer Creation (Advanced)
For creating Windows installers, consider:
- [NSIS](https://nsis.sourceforge.io/) (Nullsoft Scriptable Install System)
- [Inno Setup](https://jrsoftware.org/isinfo.php)
- [WiX Toolset](https://wixtoolset.org/)

## Development Workflow

### Quick Development Build
```cmd
REM Set environment
set QT_DIR=C:\Qt\6.6.3\msvc2022_64

REM Build
scripts\build_windows_enhanced.bat

REM Test
build\src\ui\qt\anyclick_gui.exe

REM Package when ready
scripts\package_windows_portable.bat
```

### Continuous Integration
The project includes GitHub Actions for automated Windows builds:
- **File**: `.github/workflows/build.yml`
- **Triggers**: Push to main, pull requests
- **Platforms**: Windows, macOS, Ubuntu

## Performance Tips

1. **Use SSD**: Builds are much faster on SSD storage
2. **Parallel Builds**: Use `--parallel` flag for faster builds
3. **Incremental Builds**: Don't clean build directory unless necessary
4. **Visual Studio**: Use Visual Studio IDE for debugging and development

## Support

If you encounter build issues:
1. Check all prerequisites are installed
2. Verify environment variables are set correctly
3. Run from Visual Studio Developer Command Prompt
4. Check the build output for specific error messages
5. Ensure you have sufficient disk space (at least 2GB free)

## Next Steps

After successful build:
1. Test the application thoroughly
2. Package for distribution
3. Consider code signing for production releases
4. Set up automated builds in your CI/CD pipeline
