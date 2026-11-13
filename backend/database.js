import Database from 'better-sqlite3';

const db = new Database('backend/movements.db');

// improve reliability of database writes
db.pragma('journal_mode = WAL');

// create the movement history table 
db.exec(`
    CREATE TABLE IF NOT EXISTS movements (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    zone INTEGER NOT NULL CHECK(zone BETWEEN 1 AND 3),
    timestamp TEXT NOT NULL,
    source TEXT NOT NULL DEFAULT 'pico'
    )
`);

db.exec(`
    CREATE TABLE IF NOT EXISTS pico_sync_events (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    pico_session TEXT NOT NULL,
    event_timestamp_ms INTEGER NOT NULL,
    movement_id INTEGER NOT NULL,
    UNIQUE(pico_session, event_timestamp_ms),
    FOREIGN KEY (movement_id) REFERENCES movements(id)
    )
`);

export default db;