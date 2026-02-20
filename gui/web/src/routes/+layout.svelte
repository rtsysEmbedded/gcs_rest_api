<script>
    import { onMount } from 'svelte';
    import { connectTelemetry } from '$lib/stores/telemetry.js';
    import '../app.css';

    onMount(() => {
        connectTelemetry();
    });
</script>

<slot />
