<script>
    import { telemetry } from '$lib/stores/telemetry.js';
    $: t = $telemetry;
</script>

<div class="telemetry-bar">
    <div class="group">
        <span class="label">ALT</span>
        <span class="value">{t.alt_rel?.toFixed(1)}<span class="unit">m</span></span>
    </div>
    <div class="group">
        <span class="label">GND SPD</span>
        <span class="value">{t.groundspeed?.toFixed(1)}<span class="unit">m/s</span></span>
    </div>
    <div class="group">
        <span class="label">AIR SPD</span>
        <span class="value">{t.airspeed?.toFixed(1)}<span class="unit">m/s</span></span>
    </div>
    <div class="group">
        <span class="label">VSPD</span>
        <span class="value" class:pos={t.vspeed > 0.1} class:neg={t.vspeed < -0.1}>
            {t.vspeed > 0 ? '+' : ''}{t.vspeed?.toFixed(1)}<span class="unit">m/s</span>
        </span>
    </div>
    <div class="group">
        <span class="label">HEADING</span>
        <span class="value">{t.yaw?.toFixed(0)}<span class="unit">°</span></span>
    </div>
    <div class="group">
        <span class="label">ROLL</span>
        <span class="value">{t.roll?.toFixed(1)}<span class="unit">°</span></span>
    </div>
    <div class="group">
        <span class="label">PITCH</span>
        <span class="value">{t.pitch?.toFixed(1)}<span class="unit">°</span></span>
    </div>
    <div class="group">
        <span class="label">BATT</span>
        <span class="value" class:warn={t.battery_percent < 30} class:crit={t.battery_percent < 15}>
            {t.battery_percent?.toFixed(0)}<span class="unit">%</span>
            <span class="subval">{t.battery_voltage?.toFixed(1)}V</span>
        </span>
    </div>
    <div class="group">
        <span class="label">GPS</span>
        <span class="value" class:warn={t.gps_fix < 3}>
            {t.satellites}<span class="unit">sat</span>
            <span class="subval">Fix{t.gps_fix}</span>
        </span>
    </div>
</div>

<style>
.telemetry-bar {
    display: flex;
    gap: 0;
    background: rgba(10, 15, 30, 0.95);
    border-bottom: 1px solid #1e3a5f;
    overflow-x: auto;
    font-family: 'JetBrains Mono', 'Fira Code', monospace;
}
.group {
    display: flex;
    flex-direction: column;
    align-items: center;
    padding: 6px 16px;
    border-right: 1px solid #1e293b;
    min-width: 80px;
}
.label {
    font-size: 9px;
    color: #475569;
    letter-spacing: 0.1em;
    font-weight: 600;
}
.value {
    font-size: 18px;
    color: #22d3ee;
    font-weight: 700;
    line-height: 1.2;
}
.value.pos  { color: #4ade80; }
.value.neg  { color: #f87171; }
.value.warn { color: #fbbf24; }
.value.crit { color: #f87171; animation: blink 0.8s infinite; }
.unit {
    font-size: 10px;
    color: #475569;
    margin-left: 2px;
}
.subval {
    font-size: 10px;
    color: #64748b;
    display: block;
    text-align: center;
}
@keyframes blink { 0%,100% { opacity:1 } 50% { opacity:0.3 } }
</style>
