#!/usr/bin/env bash
# scripts/dev.sh — run GCS locally with mock vehicle for development
set -euo pipefail

echo "═══════════════════════════════════"
echo "  GCS — Local Development Mode    "
echo "═══════════════════════════════════"

# Build C++ backend (native, mock vehicle)
echo ""
echo "▸ Building C++ backend (mock vehicle)..."
cmake -B build-dev \
  -DCMAKE_BUILD_TYPE=Debug \
  -DGCS_MOCK_MAVSDK=ON

cmake --build build-dev --parallel "$(nproc)"
echo "  ✓ Backend built"

# Start backend in background
echo ""
echo "▸ Starting GCS backend on :8080..."
./build-dev/api/gcs_server --port 8080 &
BACKEND_PID=$!
echo "  ✓ Backend PID: $BACKEND_PID"

# Start SvelteKit dev server (proxies API to :8080)
echo ""
echo "▸ Starting SvelteKit dev server..."
cd gui/web
npm install --silent
npm run dev &
FRONTEND_PID=$!
echo "  ✓ Frontend PID: $FRONTEND_PID"

echo ""
echo "╔══════════════════════════════════════╗"
echo "║  Open http://localhost:5173          ║"
echo "║  Mock drone telemetry is streaming  ║"
echo "║  Press Ctrl+C to stop all           ║"
echo "╚══════════════════════════════════════╝"

# Clean up on exit
trap "kill $BACKEND_PID $FRONTEND_PID 2>/dev/null; echo 'Stopped.'" EXIT
wait
