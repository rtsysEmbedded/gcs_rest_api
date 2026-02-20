// src/lib/api/client.js
const BASE = '/api';

async function post(path, body = {}) {
    const res = await fetch(`${BASE}${path}`, {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify(body)
    });
    return res.json();
}

async function get(path) {
    const res = await fetch(`${BASE}${path}`);
    return res.json();
}

export const api = {
    health:        ()           => get('/health'),
    telemetry:     ()           => get('/telemetry'),

    arm:           ()           => post('/arm'),
    disarm:        ()           => post('/disarm'),
    setMode:       (mode)       => post('/mode', { mode }),
    takeoff:       (altitude)   => post('/takeoff', { altitude }),
    land:          ()           => post('/land'),
    rtl:           ()           => post('/rtl'),

    getMission:    ()           => get('/mission'),
    uploadMission: (waypoints)  => post('/mission', waypoints),
    startMission:  ()           => post('/mission/start'),
    clearMission:  ()           => post('/mission/clear'),
};
