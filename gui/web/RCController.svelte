<script>
    import { onMount, onDestroy } from 'svelte';
    import { browser } from '$app/environment';
    import {
        rcConnected, rcGamepadId, rcChannels, rcButtonState,
        rcEnabled, rcArmed, rcDisplay, RC_MAP,
        startRC, stopRC
    } from '$lib/stores/rc.js';

    export let compact = false;  // compact mode for embedding in main HUD

    let calibrating = false;
    let axisDeadzone = 0.05;

    onMount(() => {
        if (browser) startRC();
    });
    onDestroy(() => {
        if (browser) stopRC();
    });

    // Channel bar width as %
    function channelWidth(pwm) {
        return ((pwm - 1000) / 1000 * 100).toFixed(1);
    }

    function channelColor(pwm) {
        const pct = (pwm - 1000) / 1000;
        if (pct < 0.1) return '#ef4444';
        if (pct > 0.9) return '#f59e0b';
        return '#22d3ee';
    }
</script>

<div class="rc-panel" class:compact>

    <!-- ── Header ─────────────────────────────────────────────────────────── -->
    <div class="rc-header">
        <div class="rc-title">
            <span class="icon">🎮</span>
            RC CONTROLLER
        </div>
        <div class="rc-status" class:connected={$rcConnected}>
            {#if $rcConnected}
                <span class="dot">●</span> CONNECTED
            {:else}
                <span class="dot">○</span> PLUG IN T8L via USB
            {/if}
        </div>
        <label class="toggle-label">
            <input type="checkbox" bind:checked={$rcEnabled} />
            <span class="toggle-text">{$rcEnabled ? 'ENABLED' : 'DISABLED'}</span>
        </label>
    </div>

    {#if $rcConnected}

    <!-- ── Gamepad ID ─────────────────────────────────────────────────────── -->
    {#if !compact}
    <div class="gamepad-id">{$rcGamepadId}</div>
    {/if}

    <!-- ── Arm status banner ─────────────────────────────────────────────── -->
    <div class="arm-banner" class:armed={$rcArmed}>
        {#if $rcArmed}
            ⚡ ARMED — Button 1 to DISARM
        {:else}
            ○ DISARMED — Button 1 to ARM
        {/if}
    </div>

    <!-- ── Stick axes (channels 1-4) ─────────────────────────────────────── -->
    <div class="section-label">STICKS</div>
    <div class="axes-grid">
        {#each Object.entries(RC_MAP.axes) as [axisIdx, map]}
            {@const pwm = $rcChannels[map.channel - 1]}
            <div class="axis-row">
                <span class="ch-label">CH{map.channel}</span>
                <span class="ch-name">{map.name}</span>
                <div class="bar-track">
                    <div class="bar-fill"
                         style="width:{channelWidth(pwm)}%; background:{channelColor(pwm)}">
                    </div>
                    <!-- Center marker -->
                    <div class="center-mark"></div>
                </div>
                <span class="pwm-val">{pwm}μs</span>
            </div>
        {/each}
    </div>

    <!-- ── Button channels ───────────────────────────────────────────────── -->
    <div class="section-label">BUTTONS</div>
    <div class="buttons-grid">
        {#each Object.entries(RC_MAP.buttons) as [btnIdx, map]}
            {@const pressed = $rcButtonState[map.name] ?? false}
            {@const isArm = map.action === 'arm'}
            <div class="btn-status"
                 class:pressed
                 class:armed={isArm && $rcArmed}
                 class:disarmed={isArm && !$rcArmed}>
                <div class="btn-icon">
                    {#if map.action === 'arm'}     {$rcArmed ? '⚡' : '○'}
                    {:else if map.action === 'land'}   ↓
                    {:else if map.action === 'rtl'}    ⟳
                    {:else if map.action === 'takeoff'} ↑
                    {/if}
                </div>
                <div class="btn-name">{map.name.toUpperCase()}</div>
                <div class="btn-ch">CH{map.channel}</div>
                <div class="btn-type">{map.type}</div>
                <div class="pwm-small">{$rcChannels[map.channel - 1]}μs</div>
            </div>
        {/each}
    </div>

    <!-- ── Stick visualizer (2 sticks) ──────────────────────────────────── -->
    {#if !compact}
    <div class="sticks-visual">
        <!-- Left stick: Throttle (Y) + Yaw (X) -->
        <div class="stick-box">
            <div class="stick-label">L STICK</div>
            <svg viewBox="0 0 100 100" class="stick-svg">
                <rect x="5" y="5" width="90" height="90" rx="4"
                      fill="#0a0f1e" stroke="#1e3a5f" stroke-width="1.5"/>
                <line x1="50" y1="5" x2="50" y2="95" stroke="#1e293b" stroke-width="0.5"/>
                <line x1="5" y1="50" x2="95" y2="50" stroke="#1e293b" stroke-width="0.5"/>
                {@const yaw = ($rcChannels[3] - 1500) / 500}
                {@const thr = ($rcChannels[2] - 1500) / 500}
                {@const cx = 50 + yaw * 40}
                {@const cy = 50 - thr * 40}
                <circle cx={cx} cy={cy} r="6" fill="#22d3ee"
                        filter="url(#glow)"/>
                <defs>
                    <filter id="glow">
                        <feGaussianBlur stdDeviation="2" result="blur"/>
                        <feMerge><feMergeNode in="blur"/><feMergeNode in="SourceGraphic"/></feMerge>
                    </filter>
                </defs>
            </svg>
            <div class="stick-vals">
                <span>YAW {$rcChannels[3]}μs</span>
                <span>THR {$rcChannels[2]}μs</span>
            </div>
        </div>

        <!-- Right stick: Pitch (Y) + Roll (X) -->
        <div class="stick-box">
            <div class="stick-label">R STICK</div>
            <svg viewBox="0 0 100 100" class="stick-svg">
                <rect x="5" y="5" width="90" height="90" rx="4"
                      fill="#0a0f1e" stroke="#1e3a5f" stroke-width="1.5"/>
                <line x1="50" y1="5" x2="50" y2="95" stroke="#1e293b" stroke-width="0.5"/>
                <line x1="5" y1="50" x2="95" y2="50" stroke="#1e293b" stroke-width="0.5"/>
                {@const roll  = ($rcChannels[0] - 1500) / 500}
                {@const pitch = ($rcChannels[1] - 1500) / 500}
                {@const cx = 50 + roll  * 40}
                {@const cy = 50 - pitch * 40}
                <circle cx={cx} cy={cy} r="6" fill="#f59e0b"
                        filter="url(#glow)"/>
            </svg>
            <div class="stick-vals">
                <span>ROLL {$rcChannels[0]}μs</span>
                <span>PITCH {$rcChannels[1]}μs</span>
            </div>
        </div>
    </div>
    {/if}

    {:else}
    <!-- Not connected instructions -->
    <div class="not-connected">
        <div class="steps">
            <div class="step">
                <span class="step-n">1</span>
                On T8L: <strong>System Settings → USB Mode → HID Joystick</strong>
            </div>
            <div class="step">
                <span class="step-n">2</span>
                Connect T8L to this computer via USB-C
            </div>
            <div class="step">
                <span class="step-n">3</span>
                Move any stick to activate
            </div>
        </div>
        <div class="channel-map">
            <div class="map-title">CHANNEL MAP</div>
            <div class="map-row"><span>CH1</span> Roll</div>
            <div class="map-row"><span>CH2</span> Pitch</div>
            <div class="map-row"><span>CH3</span> Throttle</div>
            <div class="map-row"><span>CH4</span> Yaw</div>
            <div class="map-row btn"><span>BTN1</span> Arm / Disarm (toggle)</div>
            <div class="map-row btn"><span>BTN2</span> Land</div>
            <div class="map-row btn"><span>BTN3</span> RTL</div>
            <div class="map-row btn"><span>BTN4</span> Takeoff</div>
        </div>
    </div>
    {/if}

</div>

<style>
.rc-panel {
    background: #0d1526;
    border: 1px solid #1e3a5f;
    border-radius: 6px;
    overflow: hidden;
    font-family: 'JetBrains Mono', monospace;
    display: flex;
    flex-direction: column;
    gap: 0;
}

.rc-header {
    display: flex;
    align-items: center;
    gap: 10px;
    padding: 8px 12px;
    background: #080d1a;
    border-bottom: 1px solid #1e293b;
}
.rc-title {
    font-size: 11px;
    font-weight: 800;
    letter-spacing: 0.12em;
    color: #475569;
    display: flex;
    align-items: center;
    gap: 6px;
}
.rc-status {
    font-size: 10px;
    font-weight: 700;
    color: #ef4444;
    letter-spacing: 0.08em;
    flex: 1;
}
.rc-status.connected { color: #4ade80; }
.dot { font-size: 8px; }

.toggle-label {
    display: flex;
    align-items: center;
    gap: 6px;
    cursor: pointer;
}
.toggle-label input { display: none; }
.toggle-text {
    font-size: 10px;
    font-weight: 700;
    color: #22d3ee;
    border: 1px solid #164e63;
    padding: 2px 8px;
    border-radius: 3px;
    background: #083344;
}

.gamepad-id {
    font-size: 9px;
    color: #334155;
    padding: 4px 12px;
    border-bottom: 1px solid #1e293b;
    white-space: nowrap;
    overflow: hidden;
    text-overflow: ellipsis;
}

.arm-banner {
    font-size: 12px;
    font-weight: 700;
    text-align: center;
    padding: 6px;
    background: #052e16;
    color: #4ade80;
    border-bottom: 1px solid #166534;
    letter-spacing: 0.05em;
}
.arm-banner.armed {
    background: #450a0a;
    color: #f87171;
    border-bottom-color: #7f1d1d;
    animation: pulse-bg 1s infinite;
}
@keyframes pulse-bg {
    0%,100% { opacity: 1; }
    50% { opacity: 0.8; }
}

.section-label {
    font-size: 9px;
    font-weight: 700;
    letter-spacing: 0.15em;
    color: #334155;
    padding: 5px 12px 2px;
}

/* Axes */
.axes-grid {
    display: flex;
    flex-direction: column;
    gap: 4px;
    padding: 4px 12px 8px;
}
.axis-row {
    display: grid;
    grid-template-columns: 30px 70px 1fr 60px;
    align-items: center;
    gap: 6px;
}
.ch-label {
    font-size: 10px;
    color: #475569;
    font-weight: 600;
}
.ch-name {
    font-size: 10px;
    color: #64748b;
}
.bar-track {
    height: 8px;
    background: #1e293b;
    border-radius: 2px;
    position: relative;
    overflow: hidden;
}
.bar-fill {
    height: 100%;
    border-radius: 2px;
    transition: width 0.05s linear, background 0.2s;
}
.center-mark {
    position: absolute;
    left: 50%;
    top: 0;
    width: 1px;
    height: 100%;
    background: #334155;
    transform: translateX(-50%);
}
.pwm-val {
    font-size: 10px;
    color: #22d3ee;
    text-align: right;
    font-variant-numeric: tabular-nums;
}

/* Buttons */
.buttons-grid {
    display: grid;
    grid-template-columns: repeat(4, 1fr);
    gap: 6px;
    padding: 4px 12px 10px;
}
.btn-status {
    display: flex;
    flex-direction: column;
    align-items: center;
    gap: 2px;
    padding: 8px 4px;
    border-radius: 5px;
    border: 1px solid #1e293b;
    background: #0a0f1e;
    transition: all 0.1s;
}
.btn-status.pressed {
    border-color: #22d3ee;
    background: #083344;
}
.btn-status.armed {
    border-color: #7f1d1d;
    background: #450a0a;
}
.btn-icon {
    font-size: 18px;
    line-height: 1;
    color: #475569;
    transition: color 0.1s;
}
.btn-status.pressed .btn-icon { color: #22d3ee; }
.btn-status.armed   .btn-icon { color: #f87171; }
.btn-name {
    font-size: 9px;
    font-weight: 700;
    color: #64748b;
    letter-spacing: 0.08em;
}
.btn-ch   { font-size: 8px; color: #334155; }
.btn-type { font-size: 8px; color: #1e3a5f; }
.pwm-small { font-size: 9px; color: #22d3ee; font-variant-numeric: tabular-nums; }

/* Stick visualizers */
.sticks-visual {
    display: grid;
    grid-template-columns: 1fr 1fr;
    gap: 8px;
    padding: 4px 12px 12px;
}
.stick-box {
    display: flex;
    flex-direction: column;
    align-items: center;
    gap: 4px;
}
.stick-label {
    font-size: 9px;
    color: #334155;
    font-weight: 700;
    letter-spacing: 0.1em;
}
.stick-svg {
    width: 100%;
    aspect-ratio: 1;
    max-width: 120px;
}
.stick-vals {
    display: flex;
    gap: 8px;
    font-size: 9px;
    color: #475569;
}

/* Not connected */
.not-connected {
    padding: 12px;
    display: flex;
    flex-direction: column;
    gap: 12px;
}
.steps {
    display: flex;
    flex-direction: column;
    gap: 8px;
}
.step {
    display: flex;
    align-items: flex-start;
    gap: 8px;
    font-size: 11px;
    color: #64748b;
}
.step strong { color: #94a3b8; }
.step-n {
    min-width: 20px;
    height: 20px;
    border-radius: 50%;
    background: #1e293b;
    color: #22d3ee;
    font-size: 10px;
    font-weight: 700;
    display: flex;
    align-items: center;
    justify-content: center;
}
.channel-map {
    border: 1px solid #1e293b;
    border-radius: 4px;
    overflow: hidden;
}
.map-title {
    font-size: 9px;
    font-weight: 700;
    letter-spacing: 0.12em;
    color: #334155;
    padding: 4px 8px;
    background: #080d1a;
    border-bottom: 1px solid #1e293b;
}
.map-row {
    display: flex;
    align-items: center;
    gap: 10px;
    padding: 3px 8px;
    font-size: 10px;
    color: #64748b;
    border-bottom: 1px solid #0f1a2e;
}
.map-row span {
    color: #22d3ee;
    min-width: 35px;
    font-weight: 600;
}
.map-row.btn span { color: #f59e0b; }
</style>
