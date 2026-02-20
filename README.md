# GCS — Ground Control Station

A drone ground control station built with a **C++ core** and a **SvelteKit web frontend**. The C++ server runs on a Raspberry Pi, and any device (phone, tablet, laptop) connects via a web browser — no app installation needed.

```
Drone ←→ RPi (C++ Core + Web Server) ←→ Browser (SvelteKit GCS UI)
```

## Features

- **Live telemetry** via WebSocket at 10Hz (attitude, position, battery, GPS)
- **Artificial horizon** — SVG, works on any screen
- **3D quadcopter model** — Three.js, rotates with live roll/pitch/yaw
- **Map view** — MapLibre GL, follows vehicle position
- **Video stream** — MJPEG via `<img>` tag, zero plugins needed
- **Full command set** — ARM/DISARM, modes, takeoff, land, RTL
- **Mission planner** — upload/download waypoints
- **PWA** — installable on iOS/Android home screen
- **Mock vehicle** — test without real hardware

## Project Structure

```
gcs/
├── core/               # C++ vehicle abstraction + MAVLink
│   ├── include/gcs/
│   │   ├── vehicle.hpp         # IVehicle interface
│   │   └── telemetry_data.hpp  # Data structs + JSON serialization
│   └── src/
│       └── vehicle.cpp         # Mock vehicle (simulated drone)
│
├── api/                # Crow HTTP/WebSocket server
│   ├── main.cpp            # Entry point, static file serving
│   ├── rest_routes.cpp     # All REST endpoints
│   └── ws_broadcaster.hpp  # WebSocket client manager
│
├── gui/web/            # SvelteKit frontend (PWA)
│   └── src/
│       ├── lib/
│       │   ├── stores/telemetry.js     # WebSocket store
│       │   ├── api/client.js           # REST API calls
│       │   └── components/
│       │       ├── ArtificialHorizon.svelte
│       │       ├── Copter3D.svelte     # Three.js 3D view
│       │       ├── MapView.svelte      # MapLibre map
│       │       ├── CommandBar.svelte   # ARM/mode/RTL controls
│       │       └── TelemetryBar.svelte # Data readouts
│       └── routes/+page.svelte         # Main GCS dashboard
│
├── cmake/              # Cross-compile toolchain files
├── docker/             # Docker cross-compile environment
└── scripts/
    ├── dev.sh          # Local development (mock drone)
    ├── build-rpi.sh    # Cross-compile + deploy to RPi
    └── gcs.service     # systemd service for RPi
```

## Quick Start — Local Development (No Hardware)

```bash
# 1. Clone and install frontend deps
cd gui/web && npm install && cd ../..

# 2. Build C++ backend with mock vehicle
cmake -B build-dev -DGCS_MOCK_MAVSDK=ON
cmake --build build-dev

# 3. Start backend (mock drone streams telemetry)
./build-dev/api/gcs_server --port 8080

#or real mode
cmake -B build-dev -DGCS_MOCK_MAVSDK=OFF
cmake --build build-dev
./build-dev/api/gcs_server --port 8089 --device udp://:14540
# 4. In another terminal — start frontend dev server
cd gui/web && npm run dev

# 5. Open http://localhost:5173
```

Or use the convenience script:
```bash
chmod +x scripts/dev.sh
./scripts/dev.sh
```

## Deploy to Raspberry Pi

### Prerequisites

```bash
# On your dev machine — install ARM64 cross-compiler
sudo apt install gcc-aarch64-linux-gnu g++-aarch64-linux-gnu cmake nodejs npm
```

### Build and deploy

```bash
# Cross-compile and copy to RPi
DEPLOY=1 RPI_HOST=pi@raspberrypi.local ./scripts/build-rpi.sh
```

The script will:
1. Build the SvelteKit frontend
2. Cross-compile the C++ binary for ARM64
3. SCP both to the RPi
4. Install and start the systemd service

### Access the GCS

- From any device on the same WiFi: `http://raspberrypi.local`
- On phone — tap **Share → Add to Home Screen** for app-like experience

## REST API Reference

| Method | Endpoint | Description |
|--------|----------|-------------|
| GET | `/api/health` | Server health |
| GET | `/api/telemetry` | Current telemetry snapshot |
| POST | `/api/arm` | Arm vehicle |
| POST | `/api/disarm` | Disarm vehicle |
| POST | `/api/mode` | Set flight mode `{"mode":"GUIDED"}` |
| POST | `/api/takeoff` | Takeoff `{"altitude":10}` |
| POST | `/api/land` | Land |
| POST | `/api/rtl` | Return to launch |
| GET | `/api/mission` | Download mission waypoints |
| POST | `/api/mission` | Upload waypoints (array) |
| POST | `/api/mission/start` | Start mission |
| POST | `/api/mission/clear` | Clear mission |
| WS | `/ws/telemetry` | Live telemetry stream (10Hz) |
| GET | `/video` | MJPEG video stream |

## Connect a Real Drone

Replace mock vehicle with MAVSDK:

```bash
cmake -B build-dev -DGCS_MOCK_MAVSDK=OFF
cmake --build build-dev

# Connect via telemetry radio (serial)
./build-dev/api/gcs_server --device serial:///dev/ttyUSB0:57600

# Connect via UDP (e.g. SITL simulation)
./build-dev/api/gcs_server --device udp://:14550
```

## Video Streaming (RPi → Browser)

Install GStreamer on RPi, then start the pipeline:

```bash
# Receive drone video on UDP 5600 and re-serve as MJPEG on /video
gst-launch-1.0 \
  udpsrc port=5600 ! \
  h264parse ! decodebin ! \
  videoconvert ! \
  jpegenc quality=70 ! \
  multipartmux boundary=frame ! \
  tcpserversink host=0.0.0.0 port=8081
```

The GCS server will proxy `/video` from port 8081 (configure in `main.cpp`).

## RPi Network Setup — WiFi Hotspot

Make the RPi its own WiFi access point for field use (no router needed):

```bash
# Install hostapd
sudo apt install hostapd dnsmasq

# Configure: SSID=GCS-Network, clients get 192.168.4.x
# Then: http://192.168.4.1 from any connected device
```

## Roadmap

- [ ] MAVSDK integration (real drone)
- [ ] GStreamer video pipeline integration
- [ ] Mission planner (click-to-add waypoints on map)
- [ ] Parameter viewer/editor
- [ ] Geofence editor
- [ ] Multi-vehicle support
- [ ] Telemetry logging (ULog/CSV)
- [ ] RPi WiFi hotspot setup script
- [ ] 4G/LTE remote access via Tailscale
