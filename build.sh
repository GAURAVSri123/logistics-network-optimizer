#!/usr/bin/env bash
# ============================================================
#  build.sh — Logistics Network Optimizer
#  Compiles the C++17 backend server
# ============================================================

set -e

BACKEND_DIR="$(dirname "$0")/backend"
OUTPUT="$BACKEND_DIR/server"

echo "=================================================="
echo "  Logistics Network Optimizer — Build"
echo "=================================================="

if ! command -v g++ &> /dev/null; then
    echo "g++ not found. Install it:"
    echo "  sudo apt install g++   (Ubuntu/Debian)"
    echo "  brew install gcc       (macOS)"
    exit 1
fi

GXX_VERSION=$(g++ --version | head -n1)
echo "  Compiler : $GXX_VERSION"
echo "  Output   : $OUTPUT"
echo "--------------------------------------------------"

g++ -std=c++17 -O2 -Wall -o "$OUTPUT" "$BACKEND_DIR/main.cpp"

echo ""
echo "Build successful!"
echo "  Run the server:  ./backend/server"
echo "  Open frontend:   frontend/index.html"
echo "=================================================="
