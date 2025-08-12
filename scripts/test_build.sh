#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")"/.. && pwd)"
BUILD_DIR="$ROOT_DIR/build"
APP_BUNDLE="$BUILD_DIR/src/ui/qt/anyClick.app"
MAIN_BINARY="$APP_BUNDLE/Contents/MacOS/anyClick"

echo "=== Testing anyClick Build ==="

# Check if app bundle exists
if [[ ! -d "$APP_BUNDLE" ]]; then
  echo "❌ App bundle not found. Build the project first."
  exit 1
fi

echo "✓ App bundle found: $APP_BUNDLE"

# Check if main binary exists
if [[ ! -f "$MAIN_BINARY" ]]; then
  echo "❌ Main binary not found: $MAIN_BINARY"
  exit 1
fi

echo "✓ Main binary found: $MAIN_BINARY"

# Check for system Qt references (these should be eliminated)
echo -e "\n=== Checking for System Qt References ==="
if otool -L "$MAIN_BINARY" | grep -q "/opt/homebrew/opt/qt"; then
  echo "❌ System Qt references found:"
  otool -L "$MAIN_BINARY" | grep "/opt/homebrew/opt/qt"
  echo "This will cause runtime conflicts!"
else
  echo "✓ No system Qt references found"
fi

# Check for bundled Qt frameworks
echo -e "\n=== Checking Bundled Qt Frameworks ==="
FRAMEWORKS_DIR="$APP_BUNDLE/Contents/Frameworks"
if [[ -d "$FRAMEWORKS_DIR" ]]; then
  echo "✓ Frameworks directory exists: $FRAMEWORKS_DIR"
  
  # Count Qt frameworks
  QT_FRAMEWORKS=$(find "$FRAMEWORKS_DIR" -name "Qt*.framework" -type d | wc -l)
  echo "Found $QT_FRAMEWORKS Qt frameworks"
  
  # List them
  find "$FRAMEWORKS_DIR" -name "Qt*.framework" -type d | while read -r fw; do
    echo "  - $(basename "$fw")"
  done
else
  echo "❌ Frameworks directory not found"
fi

# Check for Qt plugins
echo -e "\n=== Checking Qt Plugins ==="
PLUGINS_DIR="$APP_BUNDLE/Contents/PlugIns"
if [[ -d "$PLUGINS_DIR" ]]; then
  echo "✓ Plugins directory exists: $PLUGINS_DIR"
  
  # Check for platform plugins
  if [[ -d "$PLUGINS_DIR/platforms" ]]; then
    echo "✓ Platform plugins directory exists"
    ls -la "$PLUGINS_DIR/platforms/"
  else
    echo "❌ Platform plugins directory not found"
  fi
  
  # Check for QML plugins
  if [[ -d "$PLUGINS_DIR/qml" ]]; then
    echo "✓ QML plugins directory exists"
    find "$PLUGINS_DIR/qml" -type d | head -5
  else
    echo "❌ QML plugins directory not found"
  fi
else
  echo "❌ Plugins directory not found"
fi

# Check rpath settings
echo -e "\n=== Checking RPATH Settings ==="
if otool -l "$MAIN_BINARY" | grep -A1 "cmd LC_RPATH" | grep -q "@executable_path/../Frameworks"; then
  echo "✓ RPATH correctly set to @executable_path/../Frameworks"
else
  echo "❌ RPATH not correctly set"
  otool -l "$MAIN_BINARY" | grep -A1 "cmd LC_RPATH" || echo "No RPATH found"
fi

echo -e "\n=== Build Test Complete ==="
echo "If all checks pass, the app should run without Qt conflicts."
echo "To test the app, run: $MAIN_BINARY"
