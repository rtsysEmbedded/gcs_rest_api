// src/lib/stores/telemetry.js
import { writable, derived } from 'svelte/store';

// Default telemetry state
const defaults = {
    roll: 0, pitch: 0, yaw: 0,
    lat: 48.8566, lon: 2.3522,
    alt_msl: 0, alt_rel: 0,
    groundspeed: 0, airspeed: 0, vspeed: 0,
    battery_voltage: 0, battery_percent: 0,
    satellites: 0, gps_fix: 0,
    mode: 'UNKNOWN',
    armed: false,
    connected: false,
    timestamp_ms: 0
};

export const telemetry    = writable({ ...defaults });
export const wsConnected  = writable(false);

// Derived convenience stores
export const isArmed      = derived(telemetry, $t => $t.armed);
export const batteryLow   = derived(telemetry, $t => $t.battery_percent < 20);
export const hasGpsFix    = derived(telemetry, $t => $t.gps_fix >= 3);
export const isConnected  = derived(telemetry, $t => $t.connected);

let ws = null;
let reconnectTimer = null;

export function connectTelemetry() {
    if (ws) return;

    const proto = window.location.protocol === 'https:' ? 'wss' : 'ws';
    const url   = `${proto}://${window.location.host}/ws/telemetry`;

    function connect() {
        ws = new WebSocket(url);

        ws.onopen = () => {
            wsConnected.set(true);
            console.log('[GCS] WebSocket connected');
        };

        ws.onmessage = (e) => {
            try {
                const data = JSON.parse(e.data);
                telemetry.set(data);
            } catch {}
        };

        ws.onclose = () => {
            ws = null;
            wsConnected.set(false);
            telemetry.update(t => ({ ...t, connected: false }));
            console.warn('[GCS] WebSocket disconnected, reconnecting in 2s...');
            reconnectTimer = setTimeout(connect, 2000);
        };

        ws.onerror = () => ws.close();
    }

    connect();
}

export function disconnectTelemetry() {
    clearTimeout(reconnectTimer);
    ws?.close();
    ws = null;
}
