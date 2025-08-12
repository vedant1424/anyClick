# anyClick Build Instructions

## Overview
This document explains how to build the anyClick application on macOS, with specific focus on resolving Qt framework conflicts that prevent the application from running.

## Prerequisites

### Required Software
- **macOS 10.15 or later**
- **Homebrew** (for package management)
- **Xcode Command Line Tools** (for compilation)

### Required Packages
Install the following packages using Homebrew:

```bash
# Install Qt 6
brew install qt

# Install OpenSSL 3
brew install openssl@3

# Install Protobuf
brew install protobuf

# Install CMake (if not already installed)
brew install cmake
```

## Build Process

### 1. Automatic Build (Recommended)
The easiest way to build is using the automated build script:

```bash
# Make scripts executable (first time only)
chmod +x scripts/*.sh

# Run the build script
./scripts/build_macos.sh
```

This script will:
- ✅ Check Qt installation
- ✅ Uninstall any existing anyClick installations
- ✅ Clean previous build artifacts
- ✅ Build the application with proper Qt bundling
- ✅ Package the app bundle
- ✅ Run verification tests

### 2. Manual Build
If you prefer to build manually:

```bash
# Create build directory
mkdir -p build

# Configure with CMake
cmake -S . -B build \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="/opt/homebrew/opt/qt;/opt/homebrew/opt/protobuf" \
  -DOPENSSL_ROOT_DIR="/opt/homebrew/opt/openssl@3" \
  -DOPENSSL_LIBRARIES="/opt/homebrew/opt/openssl@3/lib"

# Build the application
cmake --build build --target anyclick_gui -j

# Package the application
export QT_PATH="/opt/homebrew/opt/qt"
./scripts/package_macos_local.sh
```

## Troubleshooting

### Qt Framework Conflicts
If you encounter errors like:
```
Class QT_ROOT_LEVEL_POOL__THESE_OBJECTS_WILL_BE_RELEASED_WHEN_QAPP_GOES_OUT_OF_SCOPE is implemented in both /opt/homebrew/Cellar/qt/... and .../anyClick.app/Contents/Frameworks/QtCore.framework
```

**Solution**: The build script automatically handles this by:
1. Ensuring only one Qt installation is used during build
2. Properly bundling Qt frameworks in the app bundle
3. Setting correct rpaths to avoid system Qt loading

### Uninstall Existing Versions
If you have multiple versions installed:

```bash
# Run the uninstall script
./scripts/uninstall.sh

# Or manually remove from common locations:
rm -rf ~/Applications/anyClick.app
rm -rf ~/Desktop/anyClick.app
rm -rf ~/Downloads/anyClick.app
sudo rm -rf /Applications/anyClick.app
```

### Verify Build
After building, verify the installation:

```bash
# Run the test script
./scripts/test_build.sh

# Check for system Qt references
otool -L build/src/ui/qt/anyClick.app/Contents/MacOS/anyClick | grep "/opt/homebrew/opt/qt"
```

If you see any `/opt/homebrew/opt/qt` references, the build didn't properly bundle Qt.

## Build Output

### Successful Build
A successful build will create:
- **App Bundle**: `build/src/ui/qt/anyClick.app`
- **DMG Package**: `build/anyClick.dmg`
- **Main Binary**: `build/src/ui/qt/anyClick.app/Contents/MacOS/anyClick`

### Testing the Build
```bash
# Run from command line
./build/src/ui/qt/anyClick.app/Contents/MacOS/anyClick

# Or double-click the app bundle
open build/src/ui/qt/anyClick.app
```

## Architecture

### Qt Bundling Strategy
The application uses a **fully self-contained** approach:
- ✅ Qt frameworks bundled in `Contents/Frameworks/`
- ✅ Qt plugins bundled in `Contents/PlugIns/`
- ✅ All dependencies use `@rpath` pointing to bundled frameworks
- ❌ No system Qt libraries loaded at runtime

### Key Files
- `scripts/build_macos.sh` - Main build automation
- `scripts/package_macos_local.sh` - Qt bundling and packaging
- `scripts/test_build.sh` - Build verification
- `scripts/uninstall.sh` - Clean removal of installations
- `src/ui/qt/CMakeLists.txt` - Qt-specific build configuration

## Development Workflow

1. **Make changes** to source code
2. **Run build script**: `./scripts/build_macos.sh`
3. **Test the app**: Double-click the generated `.app` bundle
4. **Iterate** as needed

The build script automatically handles all cleanup and ensures a fresh build every time.

## Support

If you encounter build issues:
1. Check that all prerequisites are installed
2. Run `./scripts/uninstall.sh` to clean existing installations
3. Run `./scripts/build_macos.sh` for a fresh build
4. Check the output of `./scripts/test_build.sh` for diagnostics
