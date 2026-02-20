<script>
    import { telemetry, isArmed } from '$lib/stores/telemetry.js';
    import { api } from '$lib/api/client.js';

    let loading = false;
    let feedback = '';

    const MODES = ['STABILIZE', 'ALT_HOLD', 'LOITER', 'GUIDED', 'AUTO', 'RTL', 'LAND'];

    async function cmd(fn, label) {
        loading = true;
        feedback = '';
        try {
            const res = await fn();
            feedback = res.success ? `✓ ${label}` : `✗ ${label} failed`;
        } catch (e) {
            feedback = `✗ Error: ${e.message}`;
        } finally {
            loading = false;
            setTimeout(() => feedback = '', 3000);
        }
    }
</script>

<div class="cmd-bar">
    <!-- Status pills -->
    <div class="status-row">
        <span class="pill" class:green={$telemetry.connected} class:red={!$telemetry.connected}>
            {$telemetry.connected ? '● CONNECTED' : '○ DISCONNECTED'}
        </span>
        <span class="pill" class:red={$isArmed} class:gray={!$isArmed}>
            {$isArmed ? '⚡ ARMED' : '○ DISARMED'}
        </span>
        <span class="pill mode">{$telemetry.mode}</span>
        <span class="pill" class:green={$telemetry.gps_fix >= 3} class:red={$telemetry.gps_fix < 3}>
            GPS {$telemetry.satellites}sat
        </span>
        <span class="pill" class:red={$telemetry.battery_percent < 20}>
            🔋 {$telemetry.battery_percent?.toFixed(0)}%
        </span>
    </div>

    <!-- Command buttons -->
    <div class="btn-row">
        {#if !$isArmed}
            <button class="btn arm" disabled={loading}
                    on:click={() => cmd(api.arm, 'ARM')}>
                ARM
            </button>
        {:else}
            <button class="btn disarm" disabled={loading}
                    on:click={() => cmd(api.disarm, 'DISARM')}>
                DISARM
            </button>
        {/if}

        <button class="btn action" disabled={loading}
                on:click={() => cmd(() => api.takeoff(10), 'TAKEOFF 10m')}>
            ↑ TAKEOFF
        </button>

        <button class="btn action" disabled={loading}
                on:click={() => cmd(api.land, 'LAND')}>
            ↓ LAND
        </button>

        <button class="btn rtl" disabled={loading}
                on:click={() => cmd(api.rtl, 'RTL')}>
            ⟳ RTL
        </button>

        <!-- Mode selector -->
        <select class="mode-select" disabled={loading}
                on:change={e => cmd(() => api.setMode(e.target.value), `MODE ${e.target.value}`)}>
            {#each MODES as mode}
                <option value={mode} selected={$telemetry.mode === mode}>{mode}</option>
            {/each}
        </select>
    </div>

    {#if feedback}
        <div class="feedback">{feedback}</div>
    {/if}
</div>

<style>
.cmd-bar {
    display: flex;
    flex-direction: column;
    gap: 8px;
    padding: 10px 14px;
    background: rgba(15, 23, 42, 0.95);
    border-top: 1px solid #1e3a5f;
    font-family: 'JetBrains Mono', 'Fira Code', monospace;
}
.status-row, .btn-row {
    display: flex;
    gap: 8px;
    align-items: center;
    flex-wrap: wrap;
}
.pill {
    font-size: 11px;
    padding: 3px 8px;
    border-radius: 4px;
    background: #1e293b;
    color: #94a3b8;
    border: 1px solid #334155;
    font-weight: 600;
    letter-spacing: 0.05em;
}
.pill.green  { color: #4ade80; border-color: #166534; background: #052e16; }
.pill.red    { color: #f87171; border-color: #7f1d1d; background: #450a0a; }
.pill.gray   { color: #64748b; }
.pill.mode   { color: #22d3ee; border-color: #164e63; background: #083344; }

.btn {
    padding: 7px 16px;
    border-radius: 5px;
    font-size: 12px;
    font-weight: 700;
    letter-spacing: 0.08em;
    cursor: pointer;
    border: 1px solid transparent;
    transition: all 0.15s;
}
.btn:disabled { opacity: 0.4; cursor: not-allowed; }
.btn.arm     { background: #15803d; color: #f0fdf4; border-color: #166534; }
.btn.disarm  { background: #991b1b; color: #fef2f2; border-color: #7f1d1d; }
.btn.action  { background: #1e40af; color: #eff6ff; border-color: #1d4ed8; }
.btn.rtl     { background: #92400e; color: #fffbeb; border-color: #78350f; }
.btn:not(:disabled):hover { filter: brightness(1.15); }

.mode-select {
    padding: 7px 10px;
    border-radius: 5px;
    background: #1e293b;
    color: #94a3b8;
    border: 1px solid #334155;
    font-size: 12px;
    font-family: inherit;
    cursor: pointer;
    margin-left: auto;
}

.feedback {
    font-size: 12px;
    color: #22d3ee;
    padding: 2px 0;
}
</style>
