#!/usr/bin/env bash
# Cross-compile ZoomPlus Reborn (Windows x86_64) from Linux/WSL2 using MinGW-w64.
set -euo pipefail
cd "$(dirname "$0")"

BUILD_DIR=build
CONFIG=${1:-Release}

cmake -S . -B "$BUILD_DIR" -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64-x86_64.cmake \
  -DCMAKE_BUILD_TYPE="$CONFIG" >/dev/null

cmake --build "$BUILD_DIR" --parallel

echo "Built: $BUILD_DIR/ZoomPlus.exe"
x86_64-w64-mingw32-strip "$BUILD_DIR/ZoomPlus.exe" 2>/dev/null || true
ls -la "$BUILD_DIR/ZoomPlus.exe"
