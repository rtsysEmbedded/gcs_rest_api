<script>
    import { onMount, onDestroy } from 'svelte';
    import { browser } from '$app/environment';
    import { telemetry } from '$lib/stores/telemetry.js';

    let mapContainer;
    let map, marker;

    onMount(async () => {
        if (!browser) return;

        const maplibregl = (await import('maplibre-gl')).default;
        await import('maplibre-gl/dist/maplibre-gl.css');
        map = new maplibregl.Map({
            container: mapContainer,
            style: {
                version: 8,
                sources: {
                    osm: {
                        type: 'raster',
                        tiles: ['https://tile.openstreetmap.org/{z}/{x}/{y}.png'],
                        tileSize: 256,
                        attribution: '© OpenStreetMap contributors'
                    }
                },
                layers: [{ id: 'osm', type: 'raster', source: 'osm' }]
            },
            center: [$telemetry.lon, $telemetry.lat],
            zoom: 16
        });

        map.addControl(new maplibregl.NavigationControl(), 'top-right');

        // Custom drone marker element
        const el = document.createElement('div');
        el.className = 'drone-marker';
        el.innerHTML = `
            <svg width="32" height="32" viewBox="0 0 32 32">
                <polygon points="16,2 20,14 30,16 20,18 16,30 12,18 2,16 12,14"
                         fill="#f59e0b" stroke="#0a0f1e" stroke-width="1.5"/>
            </svg>`;
        el.style.cssText = 'cursor:pointer; transform-origin: center;';

        marker = new maplibregl.Marker({ element: el, anchor: 'center' })
            .setLngLat([$telemetry.lon, $telemetry.lat])
            .addTo(map);

        map.on('load', () => {
            // Mission waypoints layer (populated when mission is loaded)
            map.addSource('waypoints', {
                type: 'geojson',
                data: { type: 'FeatureCollection', features: [] }
            });
            map.addLayer({
                id: 'waypoint-line',
                type: 'line',
                source: 'waypoints',
                paint: { 'line-color': '#22d3ee', 'line-width': 2, 'line-dasharray': [4, 2] }
            });
            map.addLayer({
                id: 'waypoint-points',
                type: 'circle',
                source: 'waypoints',
                paint: { 'circle-radius': 6, 'circle-color': '#22d3ee', 'circle-stroke-color': '#0a0f1e', 'circle-stroke-width': 2 }
            });
        });
    });

    // Update marker position and heading from telemetry
    $: if (marker && map && $telemetry.lat) {
        const { lat, lon, yaw } = $telemetry;
        marker.setLngLat([lon, lat]);
        // Rotate marker to heading
        const el = marker.getElement();
        if (el) el.querySelector('svg').style.transform = `rotate(${yaw}deg)`;

        // Smoothly follow vehicle
        map.easeTo({ center: [lon, lat], duration: 500 });
    }

    onDestroy(() => map?.remove());
</script>

<div bind:this={mapContainer} class="w-full h-full rounded-lg overflow-hidden" />

<style>
    :global(.drone-marker svg) {
        filter: drop-shadow(0 0 6px #f59e0b88);
        transition: transform 0.3s ease;
    }
</style>
