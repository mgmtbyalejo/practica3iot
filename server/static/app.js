// app.js — IoT Dashboard client (arquitectura.md secciones 6.2, 7.4)
const API_URL = '/api/data?limit=50&order=DESC';

let tempChart, humChart, bulbChart;
let labels = [];

async function fetchData() {
    try {
        const res = await fetch(API_URL);
        const json = await res.json();
        if (json.status === 'ok' && json.data) {
            updateDashboard(json.data);
        }
    } catch (err) {
        console.error('fetchData error:', err);
    }
}

function updateDashboard(data) {
    const reversed = data.slice().reverse();
    labels = reversed.map(r => {
        const ts = r.server_ts || r.device_ts || '';
        return ts.length > 10 ? ts.substring(11, 19) : ts;
    });

    const temps = reversed.map(r => r.temperature);
    const hums  = reversed.map(r => r.humidity);
    const bulbs = reversed.map(r => r.bulb_state);

    // Metric cards
    const last = data[0];
    if (last) {
        document.getElementById('temp-value').textContent = (last.temperature ?? '--') + ' °C';
        document.getElementById('hum-value').textContent  = (last.humidity ?? '--') + ' %';
        document.getElementById('bulb-value').textContent = last.bulb_state === 1 ? 'ON' : 'OFF';
    }

    // Charts
    tempChart.data.labels = labels;
    tempChart.data.datasets[0].data = temps;
    tempChart.update();

    humChart.data.labels = labels;
    humChart.data.datasets[0].data = hums;
    humChart.update();

    bulbChart.data.labels = labels;
    bulbChart.data.datasets[0].data = bulbs;
    bulbChart.update();

    // Latest readings table (last 10)
    const tbody = document.getElementById('latest-tbody');
    tbody.innerHTML = '';
    data.slice(0, 10).forEach(r => {
        const tr = document.createElement('tr');
        tr.innerHTML = `
            <td>${r.id}</td>
            <td>${r.temperature}</td>
            <td>${r.humidity}</td>
            <td>${r.bulb_state === 1 ? 'ON' : 'OFF'}</td>
            <td>${r.seq}</td>
            <td>${r.server_ts || ''}</td>
        `;
        tbody.appendChild(tr);
    });
}

function initCharts() {
    const commonOpts = {
        responsive: true,
        maintainAspectRatio: false,
        plugins: { legend: { display: false } },
        scales: {
            x: { ticks: { display: false } },
            y: { beginAtZero: false }
        }
    };

    const tempCtx = document.getElementById('tempChart').getContext('2d');
    tempChart = new Chart(tempCtx, {
        type: 'line',
        data: {
            labels: [],
            datasets: [{
                label: 'Temperatura (C)',
                data: [],
                borderColor: '#ef4444',
                backgroundColor: 'rgba(239, 68, 68, 0.1)',
                fill: true,
                tension: 0.3
            }]
        },
        options: { ...commonOpts, scales: { ...commonOpts.scales, y: { min: 0, max: 50 } } }
    });

    const humCtx = document.getElementById('humChart').getContext('2d');
    humChart = new Chart(humCtx, {
        type: 'line',
        data: {
            labels: [],
            datasets: [{
                label: 'Humedad (%)',
                data: [],
                borderColor: '#3b82f6',
                backgroundColor: 'rgba(59, 130, 246, 0.1)',
                fill: true,
                tension: 0.3
            }]
        },
        options: { ...commonOpts, scales: { ...commonOpts.scales, y: { min: 0, max: 100 } } }
    });

    const bulbCtx = document.getElementById('bulbChart').getContext('2d');
    bulbChart = new Chart(bulbCtx, {
        type: 'bar',
        data: {
            labels: [],
            datasets: [{
                label: 'Bombillo',
                data: [],
                backgroundColor: '#fbbf24',
                borderRadius: 4
            }]
        },
        options: {
            ...commonOpts,
            scales: { ...commonOpts.scales, y: { beginAtZero: true, max: 1, ticks: { stepSize: 1 } } }
        }
    });
}

document.addEventListener('DOMContentLoaded', () => {
    initCharts();
    fetchData();
    setInterval(fetchData, 5000);
});
