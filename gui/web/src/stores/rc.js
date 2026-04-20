// src/lib/stores/rc.js
// Manages T8L gamepad input, maps channels, sends RC overrides via WebSocket

import { writable, derived, get } from 'svelte/store';

// ── Channel mapping for RadioMaster T8L ──────────────────────────────────────
// Axes:    0=Roll, 1=Pitch, 2=Throttle, 3=Yaw  (standard Mode 2)
// Buttons: 0=ArmSwitch, 1=LandBtn, 2=RTLBtn, 3=TakeoffBtn
// Channels 1-16 in PWM microseconds (1000=min, 1500=center, 2000=max)

export const RC_MAP = {
    axes: {
        0: { channel: 1, name: 'Roll',     reverse: false },
        1: { channel: 2, name: 'Pitch',    reverse: true  }, // invert Y axis
        2: { channel: 3, name: 'Throttle', reverse: true  }, // invert for proper throttle
        3: { channel: 4, name: 'Yaw',      reverse: false },
    },
    buttons: {
        0: { channel: 5,  name: 'Arm',      type: 'toggle',  action: 'arm'      },
        1: { channel: 6,  name: 'Land',     type: 'momentary', action: 'land'   },
        2: { channel: 7,  name: 'RTL',      type: 'momentary', action: 'rtl'    },
        3: { channel: 8,  name: 'Takeoff',  type: 'momentary', action: 'takeoff'},
    }
};

// ── Stores ───────────────────────────────────────────────────────────────────
export const rcConnected   = writable(false);
export const rcGamepadId   = writable('');
export const rcChannels    = writable(new Array(16).fill(1500)); // PWM values
export const rcButtonState = writable({});  // button name → pressed bool
export const rcEnabled     = writable(true); // master enable/disable
export const rcArmed       = writable(false); // arm toggle state

// Derived — channel display with names
export const rcDisplay = derived(rcChannels, $ch => {
    return Object.entries(RC_MAP.axes).map(([axisIdx, map]) => ({
        channel: map.channel,
        name: map.name,
        value: $ch[map.channel - 1],
        percent: (($ch[map.channel - 1] - 1000) / 1000 * 100).toFixed(0)
    }));
});

// ── PWM conversion ────────────────────────────────────────────────────────────
// Gamepad axis: -1.0 to +1.0 → PWM: 1000 to 2000
function axisToPwm(value, reverse = false) {
    const v = reverse ? -value : value;
    return Math.round(1500 + v * 500);
}

// Button: pressed → 2000, released → 1000
function buttonToPwm(pressed) {
    return pressed ? 2000 : 1000;
}

// ── WebSocket RC sender ───────────────────────────────────────────────────────
let ws = null;
let animFrame = null;
let buttonPrev = {};
let armToggle = false;

export function connectRC() {
    const proto = window.location.protocol === 'https:' ? 'wss' : 'ws';
    ws = new WebSocket(`${proto}://${window.location.host}/ws/rc`);
    ws.onopen  = () => console.log('[RC] WebSocket connected');
    ws.onerror = () => {};
    ws.onclose = () => setTimeout(connectRC, 2000);
}

// ── Gamepad polling loop ──────────────────────────────────────────────────────
export function startRC() {
    connectRC();

    window.addEventListener('gamepadconnected', (e) => {
        console.log('[RC] Gamepad connected:', e.gamepad.id);
        rcConnected.set(true);
        rcGamepadId.set(e.gamepad.id);
    });

    window.addEventListener('gamepaddisconnected', () => {
        rcConnected.set(false);
        rcGamepadId.set('');
    });

    function poll() {
        animFrame = requestAnimationFrame(poll);

        if (!get(rcEnabled)) return;

        const gamepads = navigator.getGamepads();
        const gp = gamepads[0];
        if (!gp) return;

        rcConnected.set(true);

        const channels = new Array(16).fill(1500);

        // ── Map axes → channels ───────────────────────────────────────────
        for (const [axisIdx, map] of Object.entries(RC_MAP.axes)) {
            const raw = gp.axes[parseInt(axisIdx)] ?? 0;
            channels[map.channel - 1] = axisToPwm(raw, map.reverse);
        }

        // ── Map buttons → channels + trigger actions ──────────────────────
        const btnState = {};
        for (const [btnIdx, map] of Object.entries(RC_MAP.buttons)) {
            const pressed = gp.buttons[parseInt(btnIdx)]?.pressed ?? false;
            const wasPressed = buttonPrev[btnIdx] ?? false;
            btnState[map.name] = pressed;

            if (map.type === 'toggle') {
                // Toggle on rising edge (press, not hold)
                if (pressed && !wasPressed) {
                    armToggle = !armToggle;
                    rcArmed.set(armToggle);
                    triggerAction(map.action, armToggle);
                }
                channels[map.channel - 1] = buttonToPwm(armToggle);

            } else {
                // Momentary — trigger action on press
                if (pressed && !wasPressed) {
                    triggerAction(map.action, true);
                }
                channels[map.channel - 1] = buttonToPwm(pressed);
            }

            buttonPrev[btnIdx] = pressed;
        }

        rcChannels.set(channels);
        rcButtonState.set(btnState);

        // Send to backend via WebSocket
        sendChannels(channels);
    }

    poll();
}

export function stopRC() {
    cancelAnimationFrame(animFrame);
    ws?.close();
}

// ── Send channels over WebSocket ──────────────────────────────────────────────
let lastSend = 0;
function sendChannels(channels) {
    if (!ws || ws.readyState !== WebSocket.OPEN) return;

    // Rate limit to 50Hz
    const now = performance.now();
    if (now - lastSend < 20) return;
    lastSend = now;

    ws.send(JSON.stringify({ type: 'rc_channels', channels }));
}

// ── Trigger REST actions from button presses ──────────────────────────────────
async function triggerAction(action, state) {
    console.log(`[RC] Button action: ${action} (${state})`);
    try {
        switch (action) {
            case 'arm':
                await fetch(state ? '/api/arm' : '/api/disarm', { method: 'POST' });
                break;
            case 'land':
                await fetch('/api/land', { method: 'POST' });
                break;
            case 'rtl':
                await fetch('/api/rtl', { method: 'POST' });
                break;
            case 'takeoff':
                await fetch('/api/takeoff', {
                    method: 'POST',
                    headers: { 'Content-Type': 'application/json' },
                    body: JSON.stringify({ altitude: 10 })
                });
                break;
        }
    } catch (e) {
        console.error('[RC] Action failed:', e);
    }
}
