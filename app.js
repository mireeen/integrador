// ========== CONFIGURACIÓN ==========
// Conexión directa al GL.iNet (sin cloud)
const MQTT_CONFIG = {
    broker: '192.168.8.1',  // IP del GL.iNet
    port: 8000,             // Puerto WebSocket
    protocol: 'ws',
    username: 'grupo06',    // Usuario MQTT
    password: 'parking',    // Contraseña MQTT
    topics: {
        sectorA: 'navarra/parking/sector/A',
        sectorB: 'navarra/parking/sector/B',
        sectorC: 'navarra/parking/sector/C'
    }
};

const PARKING_CONFIG = {
    totalSpots: 600,  // Solo sectores A, B, C (sin especiales)
    sectors: {
        A: { start: 0, size: 200, label: 'A' },
        B: { start: 200, size: 200, label: 'B' },
        C: { start: 400, size: 200, label: 'C' }
    }
};

// ========== ESTADO GLOBAL ==========
let parkingState = new Array(PARKING_CONFIG.totalSpots).fill(0);
let mqttClient = null;
let canvas, ctx;
let parkingMapImage = new Image();
let imageLoaded = false;

// ========== COLORES ==========
const COLORS = {
    free: 'rgba(16, 185, 129, 0.7)',
    occupied: 'rgba(239, 68, 68, 0.7)'
};

// ========== INICIALIZACIÓN ==========
window.addEventListener('DOMContentLoaded', () => {
    console.log('[Init] Iniciando Smart Parking Dashboard...');

    canvas = document.getElementById('parkingCanvas');
    ctx = canvas.getContext('2d');

    parkingMapImage.src = 'parking_map.png';
    parkingMapImage.onload = () => {
        console.log('[Init] ✓ Imagen cargada');
        imageLoaded = true;
        resizeCanvas();
    };

    window.addEventListener('resize', resizeCanvas);
    connectMQTT();

    console.log('[Init] ✓ Sistema listo');
});

// ========== MQTT ==========
function connectMQTT() {
    console.log(`[MQTT] Conectando a ${MQTT_CONFIG.broker}...`);
    updateMQTTStatus('Conectando...', false);

    const clientId = 'WebClient_' + Math.random().toString(16).substr(2, 8);
    const url = `${MQTT_CONFIG.protocol}://${MQTT_CONFIG.broker}:${MQTT_CONFIG.port}/mqtt`;

    mqttClient = mqtt.connect(url, {
        clientId: clientId,
        username: MQTT_CONFIG.username || '',
        password: MQTT_CONFIG.password || '',
        clean: true,
        reconnectPeriod: 5000
    });

    mqttClient.on('connect', () => {
        console.log('[MQTT] ✓ Conectado');
        updateMQTTStatus('Conectado', true);

        Object.values(MQTT_CONFIG.topics).forEach(topic => {
            mqttClient.subscribe(topic, (err) => {
                if (!err) console.log(`[MQTT] ✓ Suscrito a ${topic}`);
            });
        });
    });

    mqttClient.on('message', (topic, payload) => {
        handleMQTTMessage(topic, payload.toString());
    });

    mqttClient.on('error', (err) => {
        console.error('[MQTT] Error:', err);
        updateMQTTStatus('Error', false);
    });

    mqttClient.on('offline', () => {
        updateMQTTStatus('Desconectado', false);
    });
}

function handleMQTTMessage(topic, payload) {
    try {
        const data = JSON.parse(payload);

        let sector = null;
        if (topic === MQTT_CONFIG.topics.sectorA) sector = 'A';
        else if (topic === MQTT_CONFIG.topics.sectorB) sector = 'B';
        else if (topic === MQTT_CONFIG.topics.sectorC) sector = 'C';

        if (sector && Array.isArray(data)) {
            updateSector(sector, data);
        }
    } catch (error) {
        console.error('[MQTT] Error:', error);
    }
}

function updateSector(sectorLabel, data) {
    const sector = PARKING_CONFIG.sectors[sectorLabel];

    for (let i = 0; i < data.length && i < sector.size; i++) {
        parkingState[sector.start + i] = data[i];
    }

    drawParking();
    updateStats();
}

// ========== CANVAS RENDERING ==========
function resizeCanvas() {
    if (!imageLoaded) return;

    const container = canvas.parentElement;
    const maxWidth = container.clientWidth - 40;
    const aspectRatio = parkingMapImage.height / parkingMapImage.width;

    canvas.width = Math.min(maxWidth, 1200);
    canvas.height = canvas.width * aspectRatio;

    drawParking();
}

function drawParking() {
    if (!imageLoaded) return;

    ctx.drawImage(parkingMapImage, 0, 0, canvas.width, canvas.height);
    drawOccupancyOverlay();
}

// ========== 🎯 CONFIGURACIÓN MANUAL DE CUADRÍCULA ==========
function drawOccupancyOverlay() {
    const scaleX = canvas.width / 740;
    const scaleY = canvas.height / 369;

    // ===== SECTOR A (Izquierda) - 8 filas =====
    // Patrón: 1 sola + 2-2 + 2-2 + 2-2 + 1 sola
    const configA = {
        offsetX: 67,
        offsetY: 180,
        cols: 24,
        spotWidth: 6.5,
        spotHeight: 11,
        gapX: 1,
        gapY: 1.5,
        rowPattern: [
            { rows: [0], gapAfter: 8 },
            { rows: [1, 2], gapAfter: 8 },
            { rows: [3, 4], gapAfter: 8 },
            { rows: [5, 6], gapAfter: 8 },
            { rows: [7], gapAfter: 0 }
        ]
    };

    // ===== SECTOR B (Centro) - 7 filas =====
    // Patrón: 1 sola + 2-2 + 2-2 + 2-2 (SIN última sola)
    const configB = {
        offsetX: 308,
        offsetY: 190,
        cols: 18,
        spotWidth: 6.5,
        spotHeight: 11,
        gapX: 1,
        gapY: 1.5,
        rowPattern: [
            { rows: [0], gapAfter: 8 },
            { rows: [1, 2], gapAfter: 8 },
            { rows: [3, 4], gapAfter: 8 },
            { rows: [5, 6], gapAfter: 0 }    // Solo hasta fila 7
        ]
    };

    // ===== SECTOR C (Derecha) - 8 filas =====
    // Patrón: 1 sola + 2-2 + 2-2 + 2-2 + 1 sola
    const configC = {
        offsetX: 500,
        offsetY: 180,
        cols: 24,
        spotWidth: 6.5,
        spotHeight: 11,
        gapX: 1,
        gapY: 1.5,
        rowPattern: [
            { rows: [0], gapAfter: 8 },
            { rows: [1, 2], gapAfter: 8 },
            { rows: [3, 4], gapAfter: 8 },
            { rows: [5, 6], gapAfter: 8 },
            { rows: [7], gapAfter: 0 }
        ]
    };

    // Dibujar sectores (índices MQTT: A=0-199, B=200-399, C=400-599)
    drawSectorWithPattern(configA, scaleX, scaleY, 0);    // Sector A: índices 0-199
    drawSectorWithPattern(configB, scaleX, scaleY, 200);  // Sector B: índices 200-399
    drawSectorWithPattern(configC, scaleX, scaleY, 400);  // Sector C: índices 400-599
}

function drawSectorWithPattern(config, scaleX, scaleY, startIndex) {
    let index = startIndex;
    let currentY = config.offsetY * scaleY;

    for (const group of config.rowPattern) {
        for (const rowIndex of group.rows) {
            for (let col = 0; col < config.cols; col++) {
                const x = config.offsetX * scaleX + col * (config.spotWidth * scaleX + config.gapX * scaleX);

                drawSpotOverlay(
                    x, currentY,
                    config.spotWidth * scaleX,
                    config.spotHeight * scaleY,
                    index,
                    false
                );
                index++;
            }
            currentY += config.spotHeight * scaleY + config.gapY * scaleY;
        }
        currentY += group.gapAfter * scaleY;
    }
}

function drawSpotOverlay(x, y, width, height, index, isSpecial = false) {
    const isOccupied = parkingState[index] === 1;
    const color = isOccupied ? COLORS.occupied : COLORS.free;

    ctx.fillStyle = color;
    ctx.fillRect(x, y, width, height);

    if (isSpecial) {
        ctx.strokeStyle = isOccupied ? '#DC2626' : '#10B981';
        ctx.lineWidth = 1.5;
        ctx.strokeRect(x, y, width, height);
    }
}

// ========== ESTADÍSTICAS ==========
function updateStats() {
    const occupied = parkingState.filter(s => s === 1).length;
    const free = PARKING_CONFIG.totalSpots - occupied;
    const occupancy = ((occupied / PARKING_CONFIG.totalSpots) * 100).toFixed(1);

    document.getElementById('free-spots').textContent = free;
    document.getElementById('occupied-spots').textContent = occupied;
    document.getElementById('occupancy').textContent = `${occupancy}%`;

    const now = new Date();
    document.getElementById('last-update').textContent = now.toLocaleTimeString('es-ES');

    document.querySelectorAll('.stat-card').forEach(card => {
        card.classList.add('updating');
        setTimeout(() => card.classList.remove('updating'), 500);
    });
}

function updateMQTTStatus(status, isConnected) {
    const statusEl = document.getElementById('mqtt-status');
    statusEl.textContent = isConnected ? '● Online' : '● Offline';
    statusEl.className = 'stat-value ' + (isConnected ? 'connected' : 'disconnected');
}

console.log('Smart Parking Navarra - Web Client');
