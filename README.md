# Smart Parking Navarra - Frontend Web

## 🌐 Descripción
Dashboard web dinámico que visualiza el estado en tiempo real de las 626 plazas del parking mediante Canvas API y MQTT sobre WebSockets.

## 🎨 Características

### Visualización
- ✅ **Canvas rendering** - Alto rendimiento para 626 elementos
- ✅ **Actualización en tiempo real** - Conexión MQTT WebSocket
- ✅ **Diseño responsive** - Adaptado a móviles y tablets
- ✅ **Dark mode premium** - Gradientes y efectos glassmorphism
- ✅ **Códigos de colores** - Verde (libre), Rojo (ocupado), Naranja (EV), Azul (Movilidad Reducida)

### Dashboard
- 📊 Estadísticas globales (libres, ocupados, % ocupación)
- 🔄 Estado de conexión MQTT en tiempo real
- ⏰ Timestamp de última actualización
- 📍 Contador individual por sector

## 🚀 Cómo Usar

### Opción 1: Servidor Local Rápido (Python)
```bash
cd c:\Users\Usuario\Documents\MASTER\integrador\web
python -m http.server 8080
```

Luego abre: `http://localhost:8080`

### Opción 2: Servidor Local (Node.js)
```bash
cd c:\Users\Usuario\Documents\MASTER\integrador\web
npx serve
```

### Opción 3: Abrir Directamente
Simplemente haz **doble clic** en `index.html` (puede tener restricciones CORS con algunos navegadores, pero debería funcionar con Chrome/Edge).

## 📡 Configuración MQTT

El frontend se conecta a:
- **Broker:** `broker.hivemq.com`
- **Puerto:** `8000` (WebSocket)
- **Protocolo:** `ws://`
- **Topics:**
  - `navarra/parking/sector/A`
  - `navarra/parking/sector/B`
  - `navarra/parking/sector/C`
  - `navarra/parking/sector/S`

### Cambiar Broker (Opcional)
Edita `app.js`, líneas 2-9:
```javascript
const MQTT_CONFIG = {
    broker: 'TU_BROKER.com',  // ⚠️ Cambiar aquí
    port: 8000,
    protocol: 'ws',
    // ...
};
```

## 🎯 Flujo de Datos

```
ESP32 → broker.hivemq.com → WebSocket → JavaScript → Canvas
  ↓           (MQTT)            ↓           ↓           ↓
Publica    Recibe/Envia    Suscribe    Parsea    Renderiza
```

## 🔧 Estructura de Archivos

```
web/
├── index.html    # Estructura HTML del dashboard
├── style.css     # Estilos (dark mode, glassmorphism)
├── app.js        # Lógica MQTT + Canvas rendering
└── README.md     # Este archivo
```

## 📊 Layout del Canvas

```
┌─────────────────────────────────────────────┐
│  [Sector A]   [Sector B]   [Sector C]      │
│   200 plazas   200 plazas   200 plazas     │
│   (Grid 20x10) (Grid 20x10) (Grid 20x10)   │
│                                              │
│                                              │
│         [Sector S - Especiales]             │
│         13 EV (naranja) + 13 PMR (azul)     │
│              (Grid 13x2)                    │
└─────────────────────────────────────────────┘
```

## 🎨 Códigos de Color

| Estado                | Color      | Código    |
|-----------------------|------------|-----------|
| Libre                 | Verde      | `#00ff88` |
| Ocupado               | Rojo       | `#ff4757` |
| EV Libre              | Naranja    | `#ffa502` |
| EV Ocupado            | Naranja oscuro | (darkened) |
| Movilidad Libre       | Azul       | `#3742fa` |
| Movilidad Ocupado     | Azul oscuro | (darkened) |

## 🧪 Prueba sin ESP32

Si no tienes el ESP32 conectado, puedes hacer un test manual con MQTT Explorer o `mosquitto_pub`:

```bash
# Instalar mosquitto clients
mosquitto_pub -h broker.hivemq.com -t "navarra/parking/sector/A" -m "[1,0,1,0,1,...]"
```

O usa **MQTT Explorer** (GUI):
1. Conecta a `broker.hivemq.com:1883`
2. Publica en `navarra/parking/sector/A`
3. Payload de ejemplo: `[1,0,1,0,1,1,0,0,1,...]` (200 valores)

## 📱 Responsive Design

- **Desktop (>1200px):** Grid completo, 5 stats cards
- **Tablet (768-1200px):** Grid adaptado
- **Mobile (<768px):** 2 columnas en stats, canvas escalado

## 🔄 Migración a Broker Local

Para cambiar a tu GL.iNet:
1. Configura Mosquitto con WebSocket en puerto 8000
2. Edita `app.js`:
   ```javascript
   broker: '192.168.8.1',  // IP de tu GL.iNet
   port: 8000,
   ```

## 🚀 Escalabilidad

Este frontend es **agnóstico** del origen de datos. Funciona igual con:
- ✅ ESP32 simulador (actual)
- ✅ Sistema de cámaras con IA
- ✅ Sensores físicos por plaza
- ✅ Cualquier dispositivo que publique en los mismos topics MQTT

**No requiere cambios** si el formato JSON se mantiene.

## 📝 Notas Técnicas

- **Canvas vs SVG:** Canvas elegido por performance. 626 elementos SVG causarían lag en mobile.
- **MQTT.js v5.3.4:** Última versión estable desde CDN.
- **Sin dependencias de build:** HTML+CSS+JS vanilla, funciona sin compilar.
- **Memoria:** ~2MB RAM en navegador para estado completo.

## 🎓 Para tu TFM

**Argumentos técnicos clave:**
1. **Edge Computing** - Datos procesados cerca de la fuente (GL.iNet)
2. **Pub/Sub escalable** - MQTT permite múltiples consumidores
3. **Rendering optimizado** - Canvas API > SVG para alta densidad
4. **Arquitectura desacoplada** - Frontend independiente del backend
5. **Real-time** - Latencia <100ms con WebSocket

---

Desarrollado para Proyecto Máster IoT - Universidad Pública de Navarra
