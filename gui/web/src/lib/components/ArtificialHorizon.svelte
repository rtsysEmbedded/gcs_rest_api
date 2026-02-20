<script>
    export let roll  = 0;  // degrees
    export let pitch = 0;  // degrees

    $: skyHeight = 50 + pitch * 1.5;  // % of circle
    $: clampedSky = Math.max(5, Math.min(95, skyHeight));
</script>

<div class="horizon-wrapper">
    <svg viewBox="0 0 200 200" class="horizon-svg">
        <defs>
            <clipPath id="horizon-clip">
                <circle cx="100" cy="100" r="88" />
            </clipPath>
        </defs>

        <!-- Rotating attitude ball -->
        <g clip-path="url(#horizon-clip)"
           transform="rotate({-roll} 100 100)">
            <!-- Sky -->
            <rect x="0" y="0" width="200" height="{clampedSky * 2}"
                  fill="#1a4a8a" />
            <!-- Ground -->
            <rect x="0" y="{clampedSky * 2}" width="200" height="200"
                  fill="#6b3a1f" />
            <!-- Horizon line -->
            <line x1="0" y1="{clampedSky * 2}" x2="200" y2="{clampedSky * 2}"
                  stroke="white" stroke-width="1.5" opacity="0.8"/>

            <!-- Pitch lines -->
            {#each [-20,-10,10,20] as deg}
                {@const y = clampedSky * 2 - deg * 1.5}
                <line x1="70" y1={y} x2="130" y2={y}
                      stroke="white" stroke-width="0.8" opacity="0.5"/>
                <text x="62" y={y+3} fill="white" font-size="7"
                      text-anchor="middle" opacity="0.6">{deg}</text>
            {/each}
        </g>

        <!-- Static border ring -->
        <circle cx="100" cy="100" r="88"
                fill="none" stroke="#334155" stroke-width="3"/>

        <!-- Roll indicator arc at top -->
        <g transform="translate(100,100)">
            {#each [-60,-45,-30,-20,-10,0,10,20,30,45,60] as deg}
                {@const rad = (deg - 90) * Math.PI / 180}
                {@const x1 = 84 * Math.cos(rad)}
                {@const y1 = 84 * Math.sin(rad)}
                {@const x2 = (deg % 30 === 0 ? 75 : 80) * Math.cos(rad)}
                {@const y2 = (deg % 30 === 0 ? 75 : 80) * Math.sin(rad)}
                <line {x1} {y1} {x2} {y2}
                      stroke="white" stroke-width={deg % 30 === 0 ? 1.5 : 0.8}
                      opacity="0.7"/>
            {/each}

            <!-- Roll pointer -->
            <polygon
                points="0,-84 -5,-74 5,-74"
                fill="#f59e0b"
                transform="rotate({roll})"
            />
        </g>

        <!-- Fixed aircraft reticle -->
        <g opacity="0.95">
            <line x1="55" y1="100" x2="85" y2="100"
                  stroke="#f59e0b" stroke-width="2.5" stroke-linecap="round"/>
            <line x1="115" y1="100" x2="145" y2="100"
                  stroke="#f59e0b" stroke-width="2.5" stroke-linecap="round"/>
            <line x1="100" y1="95" x2="100" y2="105"
                  stroke="#f59e0b" stroke-width="2.5" stroke-linecap="round"/>
            <circle cx="100" cy="100" r="3" fill="#f59e0b"/>
        </g>
    </svg>
</div>

<style>
.horizon-wrapper {
    width: 100%;
    aspect-ratio: 1;
    display: flex;
    align-items: center;
    justify-content: center;
}
.horizon-svg {
    width: 100%;
    height: 100%;
    filter: drop-shadow(0 0 8px rgba(0,0,0,0.6));
}
</style>
