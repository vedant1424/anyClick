#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")"/.. && pwd)"
APP_NAME="anyClick"

echo "=== anyClick Uninstaller ==="

# Check if app is running and kill it
if pgrep -f "anyClick" > /dev/null; then
  echo "Found running anyClick process, terminating..."
  pkill -f "anyClick" || true
  sleep 2
  echo "✓ Process terminated"
else
  echo "✓ No running anyClick process found"
fi

# Check for app in system Applications folder
if [[ -d "/Applications/$APP_NAME.app" ]]; then
  echo "Found installation in /Applications, removing..."
  sudo rm -rf "/Applications/$APP_NAME.app"
  echo "✓ Removed from /Applications"
else
  echo "✓ No installation found in /Applications"
fi

# Check for app in user's Applications folder
USER_APPS="$HOME/Applications/$APP_NAME.app"
if [[ -d "$USER_APPS" ]]; then
  echo "Found installation in user Applications, removing..."
  rm -rf "$USER_APPS"
  echo "✓ Removed from user Applications"
else
  echo "✓ No installation found in user Applications"
fi

# Check for app in Desktop (common for development)
DESKTOP_APP="$HOME/Desktop/$APP_NAME.app"
if [[ -d "$DESKTOP_APP" ]]; then
  echo "Found installation on Desktop, removing..."
  rm -rf "$DESKTOP_APP"
  echo "✓ Removed from Desktop"
else
  echo "✓ No installation found on Desktop"
fi

# Check for app in Downloads
DOWNLOADS_APP="$HOME/Downloads/$APP_NAME.app"
if [[ -d "$DOWNLOADS_APP" ]]; then
  echo "Found installation in Downloads, removing..."
  rm -rf "$DOWNLOADS_APP"
  echo "✓ Removed from Downloads"
else
  echo "✓ No installation found in Downloads"
fi

# Check for app in current workspace build directory
BUILD_APP="$ROOT_DIR/build/src/ui/qt/$APP_NAME.app"
if [[ -d "$BUILD_APP" ]]; then
  echo "Found installation in build directory, removing..."
  rm -rf "$BUILD_APP"
  echo "✓ Removed from build directory"
else
  echo "✓ No installation found in build directory"
fi

# Clean up any remaining build artifacts
BUILD_DIR="$ROOT_DIR/build"
if [[ -d "$BUILD_DIR" ]]; then
  echo "Cleaning build directory..."
  rm -rf "$BUILD_DIR"
  echo "✓ Cleaned build directory"
else
  echo "✓ No build directory found"
fi

# Check for any remaining anyClick files
echo -e "\n=== Checking for Remaining Files ==="
REMAINING_FILES=$(find "$HOME" -name "*anyClick*" -type d 2>/dev/null | grep -v "$ROOT_DIR" | head -10)
if [[ -n "$REMAINING_FILES" ]]; then
  echo "Found remaining anyClick-related directories:"
  echo "$REMAINING_FILES"
  echo "You may want to manually review and remove these."
else
  echo "✓ No remaining anyClick files found outside workspace"
fi

echo -e "\n=== Uninstall Complete ==="
echo "All anyClick installations have been removed."
echo "You can now run a fresh build using: ./scripts/build_macos.sh"
