<script>
    import { onMount, onDestroy } from 'svelte';
    import { browser } from '$app/environment';
    import { telemetry } from '$lib/stores/telemetry.js';

    let canvas;
    let renderer, scene, camera, copter, animFrame;
    let THREE;

    // Build a simple procedural quadcopter mesh (no external file needed)
    function buildCopter() {
        const group = new THREE.Group();

        const bodyMat  = new THREE.MeshPhongMaterial({ color: 0x1e293b });
        const armMat   = new THREE.MeshPhongMaterial({ color: 0x334155 });
        const propMat  = new THREE.MeshPhongMaterial({ color: 0x22d3ee, transparent: true, opacity: 0.7 });
        const motorMat = new THREE.MeshPhongMaterial({ color: 0xf59e0b });

        // Central body
        const body = new THREE.Mesh(new THREE.BoxGeometry(0.4, 0.12, 0.4), bodyMat);
        group.add(body);

        // 4 arms + motors + props
        const armPositions = [
            [ 0.55,  0.55], [-0.55,  0.55],
            [ 0.55, -0.55], [-0.55, -0.55]
        ];

        armPositions.forEach(([x, z]) => {
            const arm = new THREE.Mesh(
                new THREE.BoxGeometry(Math.abs(x) * 1.8, 0.05, 0.06), armMat
            );
            arm.position.set(x / 2, 0, z / 2);
            arm.rotation.y = Math.atan2(z, x);
            group.add(arm);

            const motor = new THREE.Mesh(
                new THREE.CylinderGeometry(0.06, 0.06, 0.08, 12), motorMat
            );
            motor.position.set(x, 0.05, z);
            group.add(motor);

            const prop = new THREE.Mesh(
                new THREE.CylinderGeometry(0.25, 0.01, 0.02, 16), propMat
            );
            prop.position.set(x, 0.1, z);
            group.add(prop);
        });

        return group;
    }

    onMount(async () => {
        if (!browser) return;

        // Dynamically import Three.js only in the browser
        THREE = await import('three');

        scene = new THREE.Scene();
        scene.background = new THREE.Color(0x0a0f1e);
        scene.fog = new THREE.Fog(0x0a0f1e, 8, 15);

        const w = canvas.clientWidth  || 300;
        const h = canvas.clientHeight || 300;
        camera = new THREE.PerspectiveCamera(45, w / h, 0.1, 100);
        camera.position.set(0, 1.8, 3.5);
        camera.lookAt(0, 0, 0);

        renderer = new THREE.WebGLRenderer({ canvas, antialias: true });
        renderer.setSize(w, h);
        renderer.setPixelRatio(window.devicePixelRatio);
        renderer.shadowMap.enabled = true;

        scene.add(new THREE.AmbientLight(0x334155, 1.5));
        const sun = new THREE.DirectionalLight(0xffffff, 2);
        sun.position.set(3, 5, 3);
        sun.castShadow = true;
        scene.add(sun);
        const fill = new THREE.PointLight(0x22d3ee, 1.5, 6);
        fill.position.set(-2, 1, 0);
        scene.add(fill);

        const grid = new THREE.GridHelper(10, 20, 0x1e3a5f, 0x0f2040);
        grid.position.y = -0.5;
        scene.add(grid);

        copter = buildCopter();
        scene.add(copter);

        let propAngle = 0;
        function animate() {
            animFrame = requestAnimationFrame(animate);
            propAngle += 0.3;
            copter.children.forEach((child, i) => {
                if (i >= 5 && (i - 5) % 3 === 2) {
                    child.rotation.y = propAngle * (i % 2 === 0 ? 1 : -1);
                }
            });
            renderer.render(scene, camera);
        }
        animate();
    });

    // React to telemetry — rotate copter in real time
    $: if (copter && THREE && $telemetry) {
        copter.rotation.x = THREE.MathUtils.degToRad($telemetry.pitch);
        copter.rotation.y = THREE.MathUtils.degToRad($telemetry.yaw);
        copter.rotation.z = THREE.MathUtils.degToRad(-$telemetry.roll);
    }

    onDestroy(() => {
        if (!browser) return;
        cancelAnimationFrame(animFrame);
        renderer?.dispose();
    });
</script>

<canvas bind:this={canvas} class="w-full h-full" />
