const PICO_URL = 'http://192.168.4.169';
import db from './database.js';

export async function fetchPicoMovements() {
    const response = await fetch(
        `${PICO_URL}/movement-sync`,
        { signal: AbortSignal.timeout(3000) }
    );

    if (!response.ok) {
        throw new Error(
            `Pico returned HTTP ${response.status}`
        );
    }

    const data = await response.json();

    if (
        !Number.isSafeInteger(data.uptimeMs) ||
        !Array.isArray(data.events)
    ) {
        throw new Error('Invalid Pico movement respose');
    }

    return data;
}

export function convertPicoTimestamp(
    eventTimestampMs,
    picoUptimeMs,
    receivedAtMs = Date.now()
) {
    const elapsedMs = picoUptimeMs - eventTimestampMs;

    if (
        !Number.isSafeInteger(eventTimestampMs) ||
        !Number.isSafeInteger(picoUptimeMs) ||
        eventTimestampMs < 0 ||
        elapsedMs < 0
    ) {
        throw new Error('Invalid Pico event timestamp');
    }

    return new Date(receivedAtMs - elapsedMs).toISOString();
}

let lastEventId = 0;
let lastUptime = 0;

export async function syncPicoMovements() {
    const data = await fetchPicoMovements();

    // if the pico restarts, start from the beginning
    if (data.uptimeMs < lastUptime) {
        lastEventId = 0;
    }

    let saved = 0;

    for (const event of data.events) {
        if (event.eventId > lastEventId) {
            const alreadySaved = db.prepare(
                'SELECT id FROM pico_sync_events WHERE pico_session = ? AND event_timestamp_ms = ?').get('pico', event.timestampMs
            );

            if (alreadySaved) {
                lastEventId = event.eventId;
                continue;
            }

            const timestamp = convertPicoTimestamp(
                event.timestampMs,
                data.uptimeMs
            );

            const result = db.prepare(
                'INSERT INTO movements (zone, timestamp, source) VALUES (?, ?, ?)').run(event.zone, timestamp, 'pico');

            db.prepare(
                'INSERT INTO pico_sync_events (pico_session, event_timestamp_ms, movement_id) VALUES (?, ?, ?)'
            ).run('pico', event.timestampMs, result.lastInsertRowid);

            lastEventId = event.eventId;
            saved++;
        }
    }

    lastUptime = data.uptimeMs;

    return saved;
}

