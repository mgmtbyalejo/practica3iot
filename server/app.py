"""
server/app.py — Flask backend for IoT sensor data.
Architecture: Section 5 (DB) + Section 6 (REST API).
"""

import sqlite3
import os
from datetime import datetime, timezone
from flask import Flask, request, jsonify, render_template
from flask_cors import CORS

app = Flask(__name__)
CORS(app)

DB_PATH = os.path.join(os.path.dirname(__file__), 'sensor_data.db')


def get_db():
    conn = sqlite3.connect(DB_PATH)
    conn.row_factory = sqlite3.Row
    conn.execute("PRAGMA journal_mode = WAL")
    conn.execute("PRAGMA foreign_keys = ON")
    return conn


def init_db():
    with get_db() as conn:
        conn.executescript(open(os.path.join(os.path.dirname(__file__), 'schema.sql')).read())


def validate_payload(data):
    errors = []
    if not isinstance(data.get('group_id'), str) or not data['group_id'].strip():
        errors.append("'group_id' debe ser string no vacio")
    try:
        float(data.get('temperature'))
    except (TypeError, ValueError):
        errors.append("'temperature' debe ser numerico")
    try:
        float(data.get('humidity'))
    except (TypeError, ValueError):
        errors.append("'humidity' debe ser numerico")
    bulb = data.get('bulb_state')
    if bulb not in (0, 1):
        errors.append("'bulb_state' debe ser 0 o 1")
    return errors


@app.route('/api/data', methods=['POST'])
def post_data():
    if not request.is_json:
        return jsonify({'status': 'error', 'message': 'Content-Type debe ser application/json'}), 415

    try:
        data = request.get_json(force=True)
    except Exception:
        return jsonify({'status': 'error', 'message': 'JSON malformado'}), 400

    errors = validate_payload(data)
    if errors:
        return jsonify({'status': 'error', 'message': '; '.join(errors)}), 400

    group_id = data['group_id']
    temp = float(data['temperature'])
    hum = float(data['humidity'])
    bulb = int(data['bulb_state'])
    seq = int(data.get('seq', 0))
    device_ts = data.get('device_timestamp', '')
    raw_payload = data.get('raw_payload', '')

    try:
        with get_db() as conn:
            cur = conn.execute(
                '''INSERT INTO sensor_readings
                   (group_id, temperature, humidity, bulb_state, seq, device_ts, raw_payload)
                   VALUES (?, ?, ?, ?, ?, ?, ?)''',
                (group_id, temp, hum, bulb, seq, device_ts, raw_payload)
            )
            inserted_id = cur.lastrowid
        return jsonify({
            'status': 'ok',
            'inserted_id': inserted_id,
            'server_timestamp': datetime.now(timezone.utc).strftime('%Y-%m-%dT%H:%M:%SZ')
        }), 201
    except Exception as e:
        return jsonify({'status': 'error', 'message': 'Error de base de datos'}), 500


@app.route('/api/data', methods=['GET'])
def get_data():
    group_id = request.args.get('group_id', 'G1')
    limit = min(int(request.args.get('limit', 50)), 1000)
    order = request.args.get('order', 'DESC').upper()
    order = 'DESC' if order != 'ASC' else 'ASC'
    since = request.args.get('since', '')

    with get_db() as conn:
        query = 'SELECT * FROM sensor_readings WHERE group_id = ?'
        params = [group_id]
        if since:
            query += ' AND server_ts >= ?'
            params.append(since)
        query += f' ORDER BY server_ts {order} LIMIT ?'
        params.append(limit)
        rows = conn.execute(query, params).fetchall()

    return jsonify({
        'status': 'ok',
        'count': len(rows),
        'data': [dict(r) for r in rows]
    })


@app.route('/')
def index():
    return render_template('dashboard.html')


if __name__ == '__main__':
    init_db()
    app.run(host='0.0.0.0', port=5000, debug=True)
