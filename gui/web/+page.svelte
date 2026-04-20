<script>
    import ArtificialHorizon from '$lib/components/ArtificialHorizon.svelte';
    import Copter3D           from '$lib/components/Copter3D.svelte';
    import MapView            from '$lib/components/MapView.svelte';
    import CommandBar         from '$lib/components/CommandBar.svelte';
    import TelemetryBar       from '$lib/components/TelemetryBar.svelte';
    import RCController       from '$lib/components/RCController.svelte';
    import { telemetry, wsConnected } from '$lib/stores/telemetry.js';

    let showVideo  = true;
    let show3D     = true;
    let activeTab  = 'fly'; // 'fly' | 'mission' | 'params'
</script>

<svelte:head>
    <title>GCS — Ground Control</title>
</svelte:head>

<div class="app">
    <!-- ── Top bar ──────────────────────────────────────────────────────────── -->
    <header class="topbar">
        <div class="logo">◈ GCS</div>
        <nav class="tabs">
            <button class:active={activeTab==='fly'}     on:click={() => activeTab='fly'}>FLY</button>
            <button class:active={activeTab==='mission'} on:click={() => activeTab='mission'}>MISSION</button>
            <button class:active={activeTab==='params'}  on:click={() => activeTab='params'}>PARAMS</button>
        </nav>
        <div class="ws-status" class:connected={$wsConnected}>
            {$wsConnected ? '● LIVE' : '○ OFFLINE'}
        </div>
    </header>

    <!-- ── Telemetry strip ─────────────────────────────────────────────────── -->
    <TelemetryBar />

    <!-- ── Main content ───────────────────────────────────────────────────── -->
    {#if activeTab === 'fly'}
    <div class="fly-grid">

        <!-- Video feed (top center, largest) -->
        <div class="panel video-panel">
            <div class="panel-label">VIDEO FEED</div>
            <div class="video-wrapper">
                <!-- MJPEG stream — just an img tag -->
                {#if showVideo}
                    <!-- svelte-ignore a11y-missing-attribute -->
                    <img src="/video" class="video-feed"
                         on:error={() => showVideo = false} />
                {/if}
                {#if !showVideo}
                    <div class="no-video">
                        <span>📡 No video stream</span>
                        <small>Start video on RPi: <code>gcs-core --video</code></small>
                    </div>
                {/if}

                <!-- Overlay telemetry on video -->
                <div class="video-overlay">
                    <span class="ov-mode">{$telemetry.mode}</span>
                    <span class="ov-alt">▲ {$telemetry.alt_rel?.toFixed(1)}m</span>
                    <span class="ov-spd">→ {$telemetry.groundspeed?.toFixed(1)}m/s</span>
                </div>
            </div>
        </div>

        <!-- Artificial Horizon -->
        <div class="panel">
            <div class="panel-label">ATTITUDE</div>
            <ArtificialHorizon roll={$telemetry.roll} pitch={$telemetry.pitch} />
        </div>

        <!-- 3D Copter -->
        <div class="panel copter-panel">
            <div class="panel-label">3D VIEW</div>
            <Copter3D />
        </div>

        <!-- RC Controller -->
        <div class="panel rc-wrap">
            <RCController />
        </div>

        <!-- Map -->
        <div class="panel map-panel">
            <div class="panel-label">MAP</div>
            <MapView />
        </div>

    </div>

    {:else if activeTab === 'mission'}
    <div class="mission-placeholder">
        <MapView />
        <div class="mission-sidebar">
            <h3>Mission Planner</h3>
            <p class="hint">Click on the map to add waypoints</p>
            <!-- Mission editor goes here -->
        </div>
    </div>

    {:else if activeTab === 'params'}
    <div class="params-placeholder">
        <p>Parameter editor — coming soon</p>
    </div>
    {/if}

    <!-- ── Command bar (always visible) ───────────────────────────────────── -->
    <CommandBar />
</div>

<style>
:global(*, *::before, *::after) { box-sizing: border-box; margin: 0; padding: 0; }
:global(body) {
    background: #0a0f1e;
    color: #e2e8f0;
    font-family: 'JetBrains Mono', 'Fira Code', 'Courier New', monospace;
    overflow: hidden;
    height: 100dvh;
}

.app {
    display: grid;
    grid-template-rows: 44px auto 1fr auto;
    height: 100dvh;
    overflow: hidden;
}

/* Top bar */
.topbar {
    display: flex;
    align-items: center;
    gap: 16px;
    padding: 0 16px;
    background: #060b18;
    border-bottom: 1px solid #1e3a5f;
}
.logo {
    font-size: 16px;
    font-weight: 800;
    color: #22d3ee;
    letter-spacing: 0.1em;
}
.tabs {
    display: flex;
    gap: 2px;
    flex: 1;
}
.tabs button {
    background: none;
    border: none;
    color: #475569;
    font-family: inherit;
    font-size: 11px;
    font-weight: 700;
    letter-spacing: 0.1em;
    padding: 6px 14px;
    cursor: pointer;
    border-bottom: 2px solid transparent;
    transition: all 0.15s;
}
.tabs button.active { color: #22d3ee; border-bottom-color: #22d3ee; }
.tabs button:hover  { color: #94a3b8; }

.ws-status {
    font-size: 11px;
    font-weight: 700;
    color: #475569;
    letter-spacing: 0.08em;
}
.ws-status.connected { color: #4ade80; }

/* Fly grid */
.fly-grid {
    display: grid;
    grid-template-columns: 1fr 200px 200px 260px;
    grid-template-rows: 1fr 1fr;
    gap: 4px;
    padding: 4px;
    overflow: hidden;
    height: 100%;
}

.panel {
    background: #0d1526;
    border: 1px solid #1e3a5f;
    border-radius: 6px;
    overflow: hidden;
    position: relative;
    display: flex;
    flex-direction: column;
}

.panel-label {
    font-size: 9px;
    font-weight: 700;
    letter-spacing: 0.15em;
    color: #334155;
    padding: 5px 8px 3px;
    border-bottom: 1px solid #1e293b;
    background: #080d1a;
}

.video-panel {
    grid-row: 1 / 3;
}

.video-wrapper {
    flex: 1;
    position: relative;
    overflow: hidden;
}

.video-feed {
    width: 100%;
    height: 100%;
    object-fit: cover;
    display: block;
}

.no-video {
    display: flex;
    flex-direction: column;
    align-items: center;
    justify-content: center;
    height: 100%;
    gap: 8px;
    color: #334155;
}
.no-video span { font-size: 20px; }
.no-video small { font-size: 11px; color: #1e3a5f; }
.no-video code {
    font-family: monospace;
    color: #22d3ee;
    font-size: 11px;
}

.video-overlay {
    position: absolute;
    bottom: 10px;
    left: 10px;
    display: flex;
    gap: 10px;
    font-size: 13px;
    font-weight: 700;
}
.ov-mode { color: #22d3ee; background: rgba(0,0,0,0.5); padding: 2px 6px; border-radius: 3px; }
.ov-alt  { color: #4ade80; background: rgba(0,0,0,0.5); padding: 2px 6px; border-radius: 3px; }
.ov-spd  { color: #f59e0b; background: rgba(0,0,0,0.5); padding: 2px 6px; border-radius: 3px; }

.copter-panel { background: #080d1a; }
.map-panel { grid-column: 2 / 4; }
.rc-wrap { grid-column: 4; grid-row: 1 / 3; overflow-y: auto; }

/* Mission tab */
.mission-placeholder {
    display: grid;
    grid-template-columns: 1fr 280px;
    height: 100%;
    gap: 4px;
    padding: 4px;
}
.mission-sidebar {
    background: #0d1526;
    border: 1px solid #1e3a5f;
    border-radius: 6px;
    padding: 16px;
}
.mission-sidebar h3 { color: #22d3ee; margin-bottom: 8px; font-size: 14px; }
.hint { font-size: 12px; color: #475569; }

/* Params tab */
.params-placeholder {
    display: flex;
    align-items: center;
    justify-content: center;
    color: #334155;
    font-size: 14px;
}
</style>
