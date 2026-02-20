#!/usr/bin/env bash
# scripts/build-rpi.sh — cross compile for Raspberry Pi and deploy
set -euo pipefail

RPI_HOST="${RPI_HOST:-pi@raspberrypi.local}"
BUILD_DIR="build-rpi"

echo "═══════════════════════════════════════"
echo "  GCS — Build for Raspberry Pi ARM64  "
echo "═══════════════════════════════════════"

# ── 1. Build SvelteKit web frontend ─────────────────────────────────────────
echo ""
echo "▸ Building SvelteKit frontend..."
cd gui/web
npm install
npm run build
cd ../..
echo "  ✓ Frontend built → gui/web/build/"

# ── 2. Cross-compile C++ core ────────────────────────────────────────────────
echo ""
echo "▸ Cross-compiling C++ core for ARM64..."
cmake -B "$BUILD_DIR" \
  -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain-rpi-arm64.cmake \
  -DCMAKE_BUILD_TYPE=Release \
  -DGCS_MOCK_MAVSDK=ON

cmake --build "$BUILD_DIR" --parallel "$(nproc)"
echo "  ✓ Binary → $BUILD_DIR/api/gcs_server"

# ── 3. Deploy to RPi ─────────────────────────────────────────────────────────
if [ "${DEPLOY:-0}" = "1" ]; then
    echo ""
    echo "▸ Deploying to $RPI_HOST..."

    ssh "$RPI_HOST" "mkdir -p /opt/gcs/www"

    # Copy binary
    scp "$BUILD_DIR/api/gcs_server" "$RPI_HOST:/opt/gcs/"

    # Copy web assets
    scp -r gui/web/build/* "$RPI_HOST:/opt/gcs/www/"

    # Install systemd service
    scp scripts/gcs.service "$RPI_HOST:/tmp/"
    ssh "$RPI_HOST" "sudo mv /tmp/gcs.service /etc/systemd/system/ && \
                     sudo systemctl daemon-reload && \
                     sudo systemctl enable gcs && \
                     sudo systemctl restart gcs"

    echo "  ✓ Deployed! GCS running at http://raspberrypi.local:80"
fi

echo ""
echo "Done! To deploy: DEPLOY=1 RPI_HOST=pi@raspberrypi.local ./scripts/build-rpi.sh"
