#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")"/.. && pwd)"
BUILD_DIR="$ROOT_DIR/build_dev"
APP_BUNDLE="$BUILD_DIR/src/ui/qt/anyClick.app"

echo "=== anyClick Quick Development Build ==="
echo "This build uses system Qt for fast iteration"
echo "For production builds, use: ./scripts/build_macos.sh"

# Check Qt installation
if [[ ! -d "/opt/homebrew/opt/qt" ]]; then
  echo "❌ Qt not found at /opt/homebrew/opt/qt"
  echo "Please install Qt using: brew install qt"
  exit 1
fi

echo "✓ Qt installation verified"

# Clean previous dev build
if [[ -d "$BUILD_DIR" ]]; then
  echo "Cleaning previous dev build..."
  rm -rf "$BUILD_DIR"
fi

# Create build directory
mkdir -p "$BUILD_DIR"

echo -e "\n=== Quick Build (No Bundling) ==="
echo "Building with system Qt for fast iteration..."

# Configure with CMake - use system Qt directly
cmake -S "$ROOT_DIR" -B "$BUILD_DIR" \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_PREFIX_PATH="/opt/homebrew/opt/qt;/opt/homebrew/opt/protobuf" \
  -DOPENSSL_ROOT_DIR="/opt/homebrew/opt/openssl@3" \
  -DOPENSSL_LIBRARIES="/opt/homebrew/opt/openssl@3/lib" \
  -DANYCLICK_DEV_BUILD=ON

# Build only the essential target
echo "Building anyclick_gui target..."
cmake --build "$BUILD_DIR" --target anyclick_gui -j

# Quick verification
if [[ -f "$APP_BUNDLE/Contents/MacOS/anyClick" ]]; then
  echo -e "\n=== Quick Build Complete ==="
  echo "✓ Application built successfully"
  echo "✓ Using system Qt (fast iteration)"
  echo ""
  echo "To test: $APP_BUNDLE/Contents/MacOS/anyClick"
  echo "To open: open $APP_BUNDLE"
  echo ""
  echo "Note: This build uses system Qt libraries."
  echo "For distribution, use: ./scripts/build_macos.sh"
else
  echo "❌ Build failed - binary not found"
  exit 1
fi
