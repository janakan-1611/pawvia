#!/usr/bin/env bash
set -euo pipefail

echo "=== PAWVIA Setup ==="
ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"

echo "[1/3] Building C++17 backend..."
cmake -S "$ROOT_DIR/backend" -B "$ROOT_DIR/backend/build" -DCMAKE_BUILD_TYPE=Release
cmake --build "$ROOT_DIR/backend/build"

echo "[2/3] Running backend tests..."
ctest --test-dir "$ROOT_DIR/backend/build" --output-on-failure

echo "[3/3] Fetching Flutter dependencies (if flutter is installed)..."
if command -v flutter >/dev/null 2>&1; then
  (cd "$ROOT_DIR/frontend" && flutter pub get)
else
  echo "Flutter SDK not found in PATH. Install Flutter from https://docs.flutter.dev/get-started/install"
fi

echo "PAWVIA setup complete."
