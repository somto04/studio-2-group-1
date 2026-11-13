import express from 'express';
import db from './database.js';
import { fetchPicoMovements, syncPicoMovements } from './picoSync.js';

const app = express();
const PORT = 3001;

// allow the server to read JSON requests
app.use(express.json());

// test endpoint
app.get('/api/test', (req, res) => {
    res.json({
        status: 'ok',
        message: 'Backend is running'
    });
});

app.get('/api/database-test', (req, res) => {
    const result = db.prepare(
        'SELECT COUNT (*) AS count FROM movements'
    ).get();

    res.json({
        status: 'ok',
        storedMovements: result.count
    });
});

app.get('/api/pico-sync-test', async (req, res) => {
    try {
        const data = await fetchPicoMovements();

        res.json({
            status: 'connected',
            uptimeMs: data.uptimeMs,
            eventCount: data.events.length,
            events: data.events
        });
    } catch (error) {
        res.status(503).json({
            status: 'disconnected',
            message: error.message
        });
    }
});

app.get('/api/save-pico-movements', async (req, res) => {
    try {
        const saved = await syncPicoMovements();

        res.json({
            message: 'Pico movements checked',
            saved: saved
        });
    } catch (error) {
        res.status(503).json({
            error: error.message
        });
    }
});

app.get('/api/movement-history', (req, res) => {
    const movements = db.prepare(`
        SELECT id, zone, timestamp, source
        FROM movements
        WHERE timestamp >= ?
        ORDER BY timestamp ASC, id ASC
        `).all(new Date(Date.now() - 24 * 60 * 60 * 1000).toISOString());

    res.json(movements);
})

app.post('/api/movements', (req, res) => {
    const { zone } = req.body;

    //only accept valid zones
    if (!Number.isInteger(zone) || zone < 1 || zone > 3) {
        return res.status(400).json({
            error: 'Zone muat be 1, 2 or 3'
        });
    }

    const timestamp = new Date().toISOString();

    const result = db.prepare(`
        INSERT INTO movements (zone, timestamp, source)
        VALUES (?, ?, ?)
        `).run(zone, timestamp, 'test');

    res.status(201).json({
        id: result.lastInsertRowid.toString(), zone, timestamp, source: 'test'
    });
});

// start the server
app.listen(PORT, () => {
    console.log(`Backend running at http://localhost:${PORT}`);
})

// check for new movements every 3 seconds
setInterval(async () => {
    try {
        const saved = await syncPicoMovements();

        if (saved > 0) {
            console.log(`Saved ${saved} Pico movement`);
        }
    }
    catch (error) {
        console.log('Pico unavailable:', error.message);
    }
     
}, 3000);