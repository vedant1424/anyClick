#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")"/.. && pwd)"
BUILD_DIR="$ROOT_DIR/build"
APP_BUNDLE="$BUILD_DIR/src/ui/qt/anyClick.app"
APP_NAME="anyClick"

# Function to uninstall existing app
uninstall_existing_app() {
  echo "Checking for existing anyClick installation..."
  
  # Check if app is running and kill it
  if pgrep -f "anyClick" > /dev/null; then
    echo "Found running anyClick process, terminating..."
    pkill -f "anyClick" || true
    sleep 2
  fi
  
  # Check for app in Applications folder
  if [[ -d "/Applications/$APP_NAME.app" ]]; then
    echo "Found existing installation in /Applications, removing..."
    sudo rm -rf "/Applications/$APP_NAME.app"
    echo "✓ Removed from /Applications"
  fi
  
  # Check for app in user's Applications folder
  USER_APPS="$HOME/Applications/$APP_NAME.app"
  if [[ -d "$USER_APPS" ]]; then
    echo "Found existing installation in user Applications, removing..."
    rm -rf "$USER_APPS"
    echo "✓ Removed from user Applications"
  fi
  
  # Check for app in Desktop (common for development)
  DESKTOP_APP="$HOME/Desktop/$APP_NAME.app"
  if [[ -d "$DESKTOP_APP" ]]; then
    echo "Found existing installation on Desktop, removing..."
    rm -rf "$DESKTOP_APP"
    echo "✓ Removed from Desktop"
  fi
  
  # Check for app in Downloads
  DOWNLOADS_APP="$HOME/Downloads/$APP_NAME.app"
  if [[ -d "$DOWNLOADS_APP" ]]; then
    echo "Found existing installation in Downloads, removing..."
    rm -rf "$DOWNLOADS_APP"
    echo "✓ Removed from Downloads"
  fi
  
  # Clean up any remaining build artifacts
  if [[ -d "$BUILD_DIR" ]]; then
    echo "Cleaning previous build directory..."
    rm -rf "$BUILD_DIR"
    echo "✓ Cleaned build directory"
  fi
  
  echo "✓ Uninstall complete"
}

# Function to check if Qt is properly installed
check_qt_installation() {
  if [[ ! -d "/opt/homebrew/opt/qt" ]]; then
    echo "❌ Qt not found at /opt/homebrew/opt/qt"
    echo "Please install Qt using: brew install qt"
    exit 1
  fi
  
  if [[ ! -f "/opt/homebrew/opt/qt/bin/macdeployqt" ]]; then
    echo "❌ macdeployqt not found. Qt installation may be incomplete."
    echo "Please reinstall Qt using: brew reinstall qt"
    exit 1
  fi
  
  echo "✓ Qt installation verified"
}

# Main build process
main() {
  echo "=== anyClick Build Process ==="
  echo "Root directory: $ROOT_DIR"
  echo "Build directory: $BUILD_DIR"
  
  # Check Qt installation first
  check_qt_installation
  
  # Uninstall existing app
  uninstall_existing_app
  
  # Set Qt path explicitly to avoid system Qt conflicts
  export CMAKE_PREFIX_PATH="/opt/homebrew/opt/qt:/opt/homebrew/opt/protobuf"
  export OPENSSL_ROOT_DIR="/opt/homebrew/opt/openssl@3"
  export OPENSSL_LIBRARIES="/opt/homebrew/opt/openssl@3/lib"
  
  echo -e "\n=== Building Application ==="
  echo "Building with Qt path: /opt/homebrew/opt/qt"
  echo "Building with Protobuf path: /opt/homebrew/opt/protobuf"
  echo "Building with OpenSSL path: /opt/homebrew/opt/openssl@3"
  
  # Create build directory
  mkdir -p "$BUILD_DIR"
  
  # Configure with CMake
  cmake -S "$ROOT_DIR" -B "$BUILD_DIR" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_PREFIX_PATH="/opt/homebrew/opt/qt;/opt/homebrew/opt/protobuf" \
    -DOPENSSL_ROOT_DIR="/opt/homebrew/opt/openssl@3" \
    -DOPENSSL_LIBRARIES="/opt/homebrew/opt/openssl@3/lib"
  
  # Build the application
  echo "Building anyclick_gui target..."
  cmake --build "$BUILD_DIR" --target anyclick_gui -j
  
  # Package the app with proper Qt bundling
  echo -e "\n=== Packaging Application ==="
  export QT_PATH="/opt/homebrew/opt/qt"
  "$ROOT_DIR/scripts/package_macos_local.sh"
  
  echo -e "\n=== Build Complete ==="
  echo "Application built at: $APP_BUNDLE"
  
  # Test the build
  if [[ -f "$APP_BUNDLE/Contents/MacOS/anyClick" ]]; then
    echo "✓ Build verification passed"
    
    # Run the test script if it exists
    if [[ -f "$ROOT_DIR/scripts/test_build.sh" ]]; then
      echo -e "\n=== Running Build Tests ==="
      "$ROOT_DIR/scripts/test_build.sh"
    fi
    
    echo -e "\n=== Ready to Test ==="
    echo "To test the application, run: $APP_BUNDLE/Contents/MacOS/anyClick"
    echo "Or double-click the app bundle: $APP_BUNDLE"
  else
    echo "❌ Build verification failed - main binary not found"
    exit 1
  fi
}

# Run main function
main "$@"


