PRAGMA foreign_keys = ON;
PRAGMA journal_mode = WAL;

CREATE TABLE IF NOT EXISTS sensor_readings (
    id          INTEGER PRIMARY KEY AUTOINCREMENT,
    group_id    TEXT    NOT NULL DEFAULT 'G1',
    temperature REAL    NOT NULL,
    humidity    REAL    NOT NULL,
    bulb_state  INTEGER NOT NULL CHECK (bulb_state IN (0, 1)),
    seq         INTEGER NOT NULL,
    device_ts   TEXT,
    server_ts   DATETIME DEFAULT CURRENT_TIMESTAMP,
    raw_payload TEXT
);

CREATE INDEX IF NOT EXISTS idx_readings_group_ts
    ON sensor_readings(group_id, server_ts DESC);

CREATE INDEX IF NOT EXISTS idx_readings_seq
    ON sensor_readings(group_id, seq DESC);
