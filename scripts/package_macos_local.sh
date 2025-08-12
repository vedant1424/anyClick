#!/usr/bin/env bash
set -euo pipefail

# Local-only macOS packaging: bundles Qt/QML and OpenSSL with ad-hoc signing and creates a DMG.
# No Apple Developer account required. Suitable for friends/family testing.

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")"/.. && pwd)"
BUILD_DIR="$ROOT_DIR/build"
APP_BUNDLE="$BUILD_DIR/src/ui/qt/anyClick.app"
QML_DIR="$ROOT_DIR/src/ui/qt"

if [[ ! -d "$APP_BUNDLE" ]]; then
  echo "App bundle not found: $APP_BUNDLE. Build first." >&2
  exit 1
fi

# Locate macdeployqt
if [[ -z "${QT_PATH:-}" ]]; then
  echo "Set QT_PATH to your Qt 6 installation, e.g. /Users/you/Qt/6.6.3/macos" >&2
  exit 1
fi
MACDEPLOYQT="$QT_PATH/bin/macdeployqt"

echo "Running macdeployqt to bundle Qt frameworks..."
"$MACDEPLOYQT" "$APP_BUNDLE" -qmldir="$QML_DIR" -qmlimport="$QML_DIR" -verbose=1

# Bundle OpenSSL 3 (Homebrew default path); update if your path differs
FW="$APP_BUNDLE/Contents/Frameworks"
mkdir -p "$FW"
if [[ -f /opt/homebrew/opt/openssl@3/lib/libssl.3.dylib ]]; then
  cp -v /opt/homebrew/opt/openssl@3/lib/libssl.3.dylib "$FW/"
  cp -v /opt/homebrew/opt/openssl@3/lib/libcrypto.3.dylib "$FW/"
  install_name_tool -add_rpath @executable_path/../Frameworks "$APP_BUNDLE/Contents/MacOS/anyClick" || true
  install_name_tool -change /opt/homebrew/opt/openssl@3/lib/libssl.3.dylib @rpath/libssl.3.dylib "$APP_BUNDLE/Contents/MacOS/anyClick"
  install_name_tool -change /opt/homebrew/opt/openssl@3/lib/libcrypto.3.dylib @rpath/libcrypto.3.dylib "$APP_BUNDLE/Contents/MacOS/anyClick"
fi

# Ensure QtDBus.framework is bundled (QtGui may depend on it on some builds)
for DBUS_PATH in \
  "$QT_PATH/lib/QtDBus.framework" \
  "/opt/homebrew/opt/qt/lib/QtDBus.framework" \
  "/usr/local/opt/qt/lib/QtDBus.framework"; do
  if [[ -d "$DBUS_PATH" ]]; then
    echo "Bundling QtDBus.framework from $DBUS_PATH"
    rsync -a "$DBUS_PATH" "$FW/" || cp -R "$DBUS_PATH" "$FW/"
    break
  fi
done

# Bundle protobuf auxiliary lib (libutf8_validity) if referenced by libprotobuf
if [[ -f /opt/homebrew/opt/protobuf/lib/libutf8_validity.dylib ]]; then
  echo "Bundling libutf8_validity.dylib"
  cp -v /opt/homebrew/opt/protobuf/lib/libutf8_validity.dylib "$FW/"
  # Point libprotobuf to @rpath for libutf8_validity
  for LPB in "$FW"/libprotobuf.*.dylib; do
    [[ -f "$LPB" ]] || continue
    install_name_tool -change /opt/homebrew/opt/protobuf/lib/libutf8_validity.dylib @rpath/libutf8_validity.dylib "$LPB" || true
  done
fi

# Critical: Fix any remaining references to system Qt to prevent conflicts
echo "Fixing Qt framework references to prevent system conflicts..."
MAIN_BINARY="$APP_BUNDLE/Contents/MacOS/anyClick"

# Check for any system Qt references
if otool -L "$MAIN_BINARY" | grep -q "/opt/homebrew/opt/qt"; then
  echo "Found system Qt references, fixing them..."
  
  # Fix Qt framework references to use @rpath
  for framework in QtCore QtGui QtQuick QtQml QtNetwork QtDBus; do
    if otool -L "$MAIN_BINARY" | grep -q "/opt/homebrew/opt/qt.*$framework"; then
      echo "Fixing $framework framework reference..."
      install_name_tool -change "/opt/homebrew/opt/qt/lib/$framework.framework/Versions/A/$framework" "@rpath/$framework.framework/Versions/A/$framework" "$MAIN_BINARY"
    fi
  done
fi

# Ensure all Qt frameworks in the bundle use @rpath
echo "Setting @rpath for bundled Qt frameworks..."
for framework_path in "$FW"/Qt*.framework; do
  if [[ -d "$framework_path" ]]; then
    framework_name=$(basename "$framework_path" .framework)
    framework_binary="$framework_path/Versions/A/$framework_name"
    if [[ -f "$framework_binary" ]]; then
      echo "Setting @rpath for $framework_name..."
      install_name_tool -id "@rpath/$framework_name.framework/Versions/A/$framework_name" "$framework_binary"
      
      # Fix dependencies within the framework
      for dep in QtCore QtGui QtQuick QtQml QtNetwork QtDBus; do
        if otool -L "$framework_binary" | grep -q "/opt/homebrew/opt/qt.*$dep"; then
          install_name_tool -change "/opt/homebrew/opt/qt/lib/$dep.framework/Versions/A/$dep" "@rpath/$dep.framework/Versions/A/$dep" "$framework_binary"
        fi
      done
    fi
  fi
done

# Verify no system Qt references remain
echo "Verifying no system Qt references remain..."
if otool -L "$MAIN_BINARY" | grep -q "/opt/homebrew/opt/qt"; then
  echo "WARNING: System Qt references still found:"
  otool -L "$MAIN_BINARY" | grep "/opt/homebrew/opt/qt"
else
  echo "✓ No system Qt references found"
fi

# Ad-hoc sign (no identity) to satisfy Gatekeeper quarantine removal
echo "Signing application bundle..."
codesign --force --deep -s - "$APP_BUNDLE"

# Create DMG
DMG="$BUILD_DIR/anyClick.dmg"
echo "Creating DMG at $DMG"
hdiutil create -volname "anyClick" -srcfolder "$APP_BUNDLE" -ov -format UDZO "$DMG"
echo "DMG created: $DMG"

echo "✓ Packaging complete!"
echo "Note: Because this is ad-hoc signed, users may need to right-click -> Open the first time to bypass Gatekeeper."

