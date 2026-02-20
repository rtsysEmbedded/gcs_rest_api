import { sveltekit } from '@sveltejs/kit/vite';
import { VitePWA } from 'vite-plugin-pwa';
import { defineConfig } from 'vite';

export default defineConfig({
    plugins: [
        sveltekit(),
        VitePWA({
            registerType: 'autoUpdate',
            manifest: {
                name: 'Ground Control Station',
                short_name: 'GCS',
                description: 'Drone Ground Control Station',
                display: 'standalone',
                background_color: '#0a0f1e',
                theme_color: '#0a0f1e',
                icons: [
                    { src: '/icon-192.png', sizes: '192x192', type: 'image/png' },
                    { src: '/icon-512.png', sizes: '512x512', type: 'image/png' }
                ]
            }
        })
    ],
    server: {
        proxy: {
            // In dev, proxy API/WS calls to the C++ backend
            '/api':   'http://localhost:8089',
            '/ws':    { target: 'ws://localhost:8089', ws: true },
            '/video': 'http://localhost:8089'
        }
    }
});
