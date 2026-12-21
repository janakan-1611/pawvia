#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
PORT="${PAWVIA_PORT:-8080}"
DB_PATH="${PAWVIA_DB_PATH:-$ROOT_DIR/backend/pawvia.db}"

echo "Starting PAWVIA C++17 backend on port $PORT (DB: $DB_PATH)..."
cd "$ROOT_DIR/backend"
./build/pawvia_server "$PORT" "$DB_PATH"
