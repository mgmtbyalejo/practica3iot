# DOCUMENTO DE ARQUITECTURA TÉCNICA VINCULANTE
## Práctica 3 — Unión de Capas IoT
### Seminario en TIC — Universidad de San Buenaventura
**Grupo:** G1  
**Hardware de referencia:** TTGO ESP32 LoRa v1  
**Sensor de referencia:** DHT22 @ GPIO 13  
**Fecha de arquitectura:** 2026-05-12  
**Versión:** 1.0-VINCULANTE  

---

## 1. RESUMEN EJECUTIVO DE LAS 3 CAPAS IoT

| Capa | Tecnología en este proyecto | Responsabilidad |
|------|----------------------------|-----------------|
| **Percepción** | ESP32 Emisor + DHT22 + GPIO aleatorio | Adquirir temperatura, humedad y estado booleano del bombillo. |
| **Red** | LoRa (SX1276) unidireccional Emisor→Receptor + WiFi (receptor) | Transporte de paquetes de campo a gateway; gateway eleva datos vía IP. |
| **Aplicación** | Servidor Flask propio + SQLite + Dashboard HTML5/Chart.js | Persistencia, exposición REST y visualización en tiempo real. |

**Materialización del flujo:**  
`DHT22 (GPIO 13)` → `ADC/GPIO interno` → `Task Lectura (Core 0 Emisor)` → `Queue` → `Task TX LoRa (Core 1 Emisor)` → `Aire 915 MHz` → `Task RX LoRa (Core 0 Receptor)` → `Filtro GROUP_ID` → `Queue` → `Task WiFi+HTTP (Core 1 Receptor)` → `POST /api/data` → `SQLite` → `GET /api/data` → `Chart.js`.

---

## 2. TAREA 1: CHECKLIST DE CUMPLIMIENTO MILIMÉTRICO (Rúbrica Página 6)

| Ítem Rúbrica (Página 6) | Puntaje | Requisito Técnico Concreto | ¿Cómo se demuestra? |
|------------------------|---------|---------------------------|---------------------|
| Integrar WiFi y LoRa. Recibir **únicamente** datos del emisor del grupo. | 1.0 | El receptor descarta todo paquete cuyo campo `group_id` != `"G1"`. No imprime ni procesa paquetes ajenos. | Captura de monitor serial del receptor mostrando rechazo de paquetes de otros grupos y aceptación exclusiva de `G1`. |
| Envío de mensajes con datos del sensor correctamente. Funciones de inicio de objetos y constructores en `setup()`. | +1.0 (2.0 total) | `setup()` ≤ 5 líneas efectivas. Todas las inicializaciones (Serial, DHT, LoRa, WiFi, objetos de estado) deben ocurrir en constructores de clases estáticas o en funciones llamadas desde `setup()`, no en líneas sueltas de inicialización dentro de `setup()`. | Inspección de código fuente: conteo de líneas en `setup()` de ambos `.ino`/`.cpp`. Evidencia de objetos instanciados globalmente con constructores que llaman a `begin()`. |
| Uso de **doble núcleo diferenciado**: funciones para LoRa, WiFi, POST HTTP, generar datos. | +1.0 (3.0 total) | Emisor: Core 0 = lectura sensores; Core 1 = TX LoRa. Receptor: Core 0 = RX LoRa; Core 1 = WiFi + HTTP POST. Cada tarea en su propia función `vTask`. Sin `delay()` en `loop()`. `loop()` ≤ 4 líneas. | Código fuente con `xTaskCreatePinnedToCore` explícito. Captura de monitor serial con prints de núcleo (`xPortGetCoreID()`). |
| Posteo a servidor **propio** (público o privado) con dashboard completamente desarrollado por el grupo. | +2.0 (5.0 total) | Servidor Flask propio. Base de datos SQLite enlazada. Dashboard con Chart.js. **Prohibido** ThingSpeak, Adafruit IO u otra plataforma preexistente. | URL accesible del servidor mostrando dashboard en vivo. Código fuente del servidor. Evidencia de base de datos con registros. |

**Restricciones de código adicionales (no negociables):**
- `setup()` ≤ 5 líneas efectivas en ambos nodos.
- `loop()` ≤ 4 líneas efectivas en ambos nodos.
- Prohibido `delay()` dentro de `loop()`.
- Uso obligatorio de constructores y funciones de inicialización de objetos.

---

## 3. TAREA 2: CONTRATO DE INTERFACES Y PAYLOAD

### 3.1 Formato del Paquete LoRa (Capa de Percepción → Capa de Red)
**Objetivo:** Eficiencia máxima en bytes sobre radio.

```
<GROUP_ID>,<TEMP>,<HUM>,<BULB>,<SEQ>

```

| Campo | Tipo | Ejemplo | Descripción |
|-------|------|---------|-------------|
| `GROUP_ID` | String fijo 2 chars | `G1` | Identificador del grupo. Parametrizable en `config.h` como `#define GROUP_ID "G1"`. |
| `TEMP` | Float string | `23.50` | Temperatura en °C, 2 decimales. |
| `HUM` | Float string | `67.00` | Humedad relativa en %, 2 decimales. |
| `BULB` | Char | `1` | Estado booleano del bombillo (`0` o `1`). |
| `SEQ` | Uint16 string | `1234` | Contador de secuencia cíclico (0-65535) para detección de pérdidas. |
| `
` | Delimitador | `0x0A` | Fin de trama. |

**Ejemplo de payload crudo (17 bytes sin delimitador, 18 con `\n`):**
```
G1,23.50,67.00,1,0042

```

**Justificación:** CSV delimitado es humanamente legible para depuración serial, no requiere librerías de serialización externas, y permite filtrado por `GROUP_ID` con un simple `strncmp` o `String::startsWith` sin parsear JSON completo en el receptor.

### 3.2 Formato del JSON HTTP POST (Receptor → Servidor Flask)
**Content-Type:** `application/json`

```json
{
  "group_id": "G1",
  "temperature": 23.50,
  "humidity": 67.00,
  "bulb_state": 1,
  "device_timestamp": "2026-05-12T12:02:00Z",
  "seq": 42
}
```

| Campo | Tipo JSON | Origen |
|-------|-----------|--------|
| `group_id` | string | Extraído del payload LoRa (índice 0). |
| `temperature` | number (float) | Extraído del payload LoRa (índice 1). |
| `humidity` | number (float) | Extraído del payload LoRa (índice 2). |
| `bulb_state` | integer (0/1) | Extraído del payload LoRa (índice 3). |
| `device_timestamp` | string ISO8601 UTC | Generado por el receptor en el momento del POST usando `time(nullptr)` si está sincronizado, o string vacío si no lo está. |
| `seq` | integer | Extraído del payload LoRa (índice 4). |

### 3.3 Parámetros de Radio LoRa (TTGO ESP32 LoRa v1 — SX1276)

| Parámetro | Valor | Notas |
|-----------|-------|-------|
| **Frecuencia** | `915E6` Hz | Banda ISM para Colombia / Américas. |
| **Spreading Factor** | `7` | Compromiso entre alcance y velocidad. |
| **Bandwidth** | `125E3` Hz (125 kHz) | Estándar. |
| **Coding Rate** | `4/5` | Estándar. |
| **Preamble** | `8` | Símbolos. |
| **Sync Word** | `0x12` | Default público. Si el aula tiene muchos grupos, cambiar a `0x34` para reducir colisiones físicas (todos los grupos de la misma clase deben acordarlo o mantener `0x12` y filtrar por software). |
| **TX Power** | `17` dBm | Máximo permitido sin sobrepasar regulaciones ISM. |

**Parametrización en `config.h`:**
```cpp
#define GROUP_ID        "G1"
#define LORA_FREQ       915E6
#define LORA_SF         7
#define LORA_BW         125E3
#define LORA_CR         5   // 4/5
#define LORA_PREAMBLE   8
#define LORA_SYNC_WORD  0x12
#define LORA_TX_POWER   17
```

---

## 4. TAREA 3: ASIGNACIÓN SAGRADA DE NÚCLEOS Y TAREAS

### 4.1 NODO EMISOR (TTGO Emisor)

| Nombre de Task | Función | Core Asignado | Prioridad FreeRTOS | Stack Size | Colas/Notificaciones usadas |
|----------------|---------|---------------|-------------------|------------|----------------------------|
| `vTaskSensorRead` | Leer DHT22 cada 5s. Generar booleano aleatorio. Formatear payload CSV. Enviar a `xQueueLoRaTx`. | **Core 0** | `tskIDLE_PRIORITY + 2` | `4096` bytes | Escribe en `xQueueLoRaTx` (Queue de 5 elementos, tipo `SensorPayload_t`). |
| `vTaskLoRaTx` | Esperar `xQueueLoRaTx`. Enviar por LoRa con `LoRa.beginPacket()` → `LoRa.print()` → `LoRa.endPacket()`. | **Core 1** | `tskIDLE_PRIORITY + 3` | `4096` bytes | Lee de `xQueueLoRaTx`. |

**Datos compartidos (Emisor):**
- `QueueHandle_t xQueueLoRaTx;` — Cola de paso de datos entre tareas.
- `volatile uint16_t packetSequence = 0;` — Variable compartida atómica (incremento simple en task de sensores, lectura en task TX; dado que solo una tarea escribe, no requiere mutex).

### 4.2 NODO RECEPTOR (TTGO Receptor)

| Nombre de Task | Función | Core Asignado | Prioridad FreeRTOS | Stack Size | Colas/Notificaciones usadas |
|----------------|---------|---------------|-------------------|------------|----------------------------|
| `vTaskLoRaRx` | `LoRa.parsePacket()`. Si hay paquete, leer string. Filtrar por `GROUP_ID`. Si coincide, parsear CSV y enviar estructura a `xQueueHttpPost`. | **Core 0** | `tskIDLE_PRIORITY + 3` | `4096` bytes | Escribe en `xQueueHttpPost` (Queue de 10 elementos, tipo `SensorPayload_t`). |
| `vTaskWifiHttp` | Máquina de estados WiFi no bloqueante. Si `CONNECTED`, leer `xQueueHttpPost` y enviar POST HTTP. Si `DISCONNECTED`, ejecutar máquina de estados de re-conexión. | **Core 1** | `tskIDLE_PRIORITY + 2` | `8192` bytes | Lee de `xQueueHttpPost`. Usa `xSemaphoreWifiState` (mutex) para proteger estado de conexión. |

**Datos compartidos (Receptor):**
- `QueueHandle_t xQueueHttpPost;` — Cola entre RX LoRa y WiFi/HTTP.
- `SemaphoreHandle_t xSemaphoreWifiState;` — Protege variable global `wifiState_t g_wifiState`.
- `wifiState_t g_wifiState` — Enum: `DISCONNECTED`, `INPUT_SSID`, `CONNECTING`, `CONNECTED`.
- `String g_ssid, g_password;` — Credenciales ingresadas por serial. Protegidas por `xSemaphoreWifiState`.

### 4.3 Estructura de datos compartida (ambos nodos)

```cpp
// En config.h o types.h
struct SensorPayload_t {
    char     group_id[4];      // "G1\0"
    float    temperature;      // °C
    float    humidity;         // %
    uint8_t  bulb_state;       // 0 o 1
    uint16_t sequence;         // Contador
    char     raw_csv[64];      // Buffer del payload original (opcional, para debug)
};
```

---

## 5. TAREA 4: ESQUEMA DE BASE DE DATOS SQL (SQLite)

### 5.1 Sentencias CREATE TABLE

```sql
-- Esquema completo, listo para copiar y pegar en schema.sql
PRAGMA foreign_keys = ON;
PRAGMA journal_mode = WAL;

CREATE TABLE IF NOT EXISTS sensor_readings (
    id          INTEGER PRIMARY KEY AUTOINCREMENT,
    group_id    TEXT    NOT NULL DEFAULT 'G1',
    temperature REAL    NOT NULL,
    humidity    REAL    NOT NULL,
    bulb_state  INTEGER NOT NULL CHECK (bulb_state IN (0, 1)),
    seq         INTEGER NOT NULL,
    device_ts   TEXT,                       -- ISO8601 enviado por el dispositivo (puede ser NULL)
    server_ts   DATETIME DEFAULT CURRENT_TIMESTAMP, -- Timestamp UTC del servidor al insertar
    raw_payload TEXT                        -- Payload LoRa crudo para auditoría
);

-- Índices para consultas rápidas del dashboard
CREATE INDEX IF NOT EXISTS idx_readings_group_ts 
    ON sensor_readings(group_id, server_ts DESC);

CREATE INDEX IF NOT EXISTS idx_readings_seq 
    ON sensor_readings(group_id, seq DESC);
```

### 5.2 Estrategia de Timestamps

| Timestamp | Fuente | Formato | Uso |
|-----------|--------|---------|-----|
| `device_ts` | Generado por ESP32 receptor (si tiene NTP) o dejado como `NULL` | `TEXT` ISO8601 UTC | Referencia del momento de medición en campo. |
| `server_ts` | `CURRENT_TIMESTAMP` de SQLite | `DATETIME` UTC automático | Fuente de verdad para ordenamiento y gráficos. |

**Nota:** Si el receptor no sincroniza NTP, `device_ts` puede omitirse en el JSON o enviarse como string vacía. El servidor debe aceptar ambos casos.

---

## 6. TAREA 5: DISEÑO DE API REST (Flask)

### 6.1 Stack Tecnológico del Servidor
- **Framework:** Flask 2.x+ (Python 3.10+)
- **Base de datos:** SQLite3 (módulo estándar `sqlite3`)
- **Servidor WSGI:** Gunicorn (producción) o `flask run` (desarrollo)
- **CORS:** `flask-cors` si el dashboard se sirve desde otro dominio (aunque se recomienda mismo origen)

### 6.2 Endpoints

#### POST `/api/data`
**Descripción:** Ingesta de datos desde el nodo receptor.

**Request:**
```http
POST /api/data HTTP/1.1
Host: servidor-grupo1.ejemplo.com
Content-Type: application/json
Content-Length: 142

{
  "group_id": "G1",
  "temperature": 23.50,
  "humidity": 67.00,
  "bulb_state": 1,
  "device_timestamp": "2026-05-12T12:02:00Z",
  "seq": 42
}
```

**Validaciones del servidor:**
1. `Content-Type` debe ser `application/json`. Si no: `415 Unsupported Media Type`.
2. Campos obligatorios: `group_id`, `temperature`, `humidity`, `bulb_state`, `seq`.
3. `group_id` debe ser string no vacío.
4. `temperature` y `humidity` deben ser numéricos (float o int).
5. `bulb_state` debe ser entero `0` o `1`.
6. `seq` debe ser entero >= 0.

**Response éxito (201 Created):**
```json
{
  "status": "ok",
  "inserted_id": 152,
  "server_timestamp": "2026-05-12T12:02:01Z"
}
```

**Response error (400 Bad Request):**
```json
{
  "status": "error",
  "message": "Campo 'bulb_state' debe ser 0 o 1"
}
```

**Response error (500 Internal Server Error):**
```json
{
  "status": "error",
  "message": "Error de base de datos"
}
```

#### GET `/api/data`
**Descripción:** Consulta histórica de lecturas para el dashboard.

**Query Parameters:**
| Parámetro | Tipo | Default | Descripción |
|-----------|------|---------|-------------|
| `group_id` | string | `G1` | Filtrar por grupo. |
| `limit` | int | `100` | Máximo registros a retornar (max 1000). |
| `order` | string | `DESC` | Orden por `server_ts`: `ASC` o `DESC`. |
| `since` | string ISO | (none) | Filtrar registros con `server_ts >= since`. |

**Request ejemplo:**
```http
GET /api/data?group_id=G1&limit=50&order=DESC HTTP/1.1
Host: servidor-grupo1.ejemplo.com
```

**Response éxito (200 OK):**
```json
{
  "status": "ok",
  "count": 50,
  "data": [
    {
      "id": 152,
      "group_id": "G1",
      "temperature": 23.50,
      "humidity": 67.00,
      "bulb_state": 1,
      "seq": 42,
      "device_ts": "2026-05-12T12:02:00Z",
      "server_ts": "2026-05-12T12:02:01Z",
      "raw_payload": null
    }
  ]
}
```

#### GET `/`
**Descripción:** Sirve el dashboard HTML estático.

**Response:** `200 OK` con `Content-Type: text/html`. El HTML incluye Chart.js vía CDN y JavaScript que hace polling a `/api/data` cada 5 segundos.

---

## 7. TAREA 6: ESPECIFICACIÓN COMPLETA DE ARQUITECTURA

### 7.1 Diagrama de Flujo de Datos (Texto Estructurado)

```
[CAPA PERCEPCIÓN — NODO EMISOR]
┌─────────────────┐     ┌─────────────────┐     ┌─────────────────┐
│   DHT22 GPIO13  │────▶│  vTaskSensorRead│────▶│  xQueueLoRaTx   │
│   (Temp/Hum)    │     │  Core 0         │     │  (5 slots)      │
└─────────────────┘     └─────────────────┘     └────────┬────────┘
┌─────────────────┐                                      │
│  GPIO Random    │──────────────────────────────────────┘
│  (Bulb 0/1)     │
└─────────────────┘
                                                         │
                              ┌──────────────────────────┘
                              ▼
                    ┌─────────────────┐
                    │  vTaskLoRaTx    │
                    │  Core 1         │
                    │  SX1276 915MHz  │
                    └────────┬────────┘
                             │ Radio LoRa
                             ▼
[CAPA RED — AIRE 915 MHz]
                             │
                             ▼
[CAPA RED/APLICACIÓN — NODO RECEPTOR]
                    ┌─────────────────┐
                    │  vTaskLoRaRx    │
                    │  Core 0         │
                    │  Filtro GROUP_ID│
                    └────────┬────────┘
                             │ Si GROUP_ID=="G1"
                             ▼
                    ┌─────────────────┐
                    │  xQueueHttpPost │
                    │  (10 slots)     │
                    └────────┬────────┘
                             │
                             ▼
                    ┌─────────────────┐     ┌─────────────────┐
                    │  vTaskWifiHttp  │◀───▶│  WiFi STA       │
                    │  Core 1         │     │  + Serial Input │
                    │  Máquina Estados│     │  (SSID/PASS)    │
                    └────────┬────────┘     └─────────────────┘
                             │ Si CONNECTED
                             ▼
[CAPA APLICACIÓN — SERVIDOR]
                    ┌─────────────────┐
                    │  POST /api/data │
                    │  Flask + SQLite │
                    └────────┬────────┘
                             │
              ┌──────────────┼──────────────┐
              ▼              ▼              ▼
        ┌─────────┐   ┌──────────┐   ┌──────────┐
        │ SQLite  │   │  GET /   │   │GET /api/ │
        │  DB     │   │ Dashboard│   │  data    │
        └────┬────┘   └────┬─────┘   └────┬─────┘
             │             │              │
             └─────────────┴──────────────┘
                           │
                           ▼
                    ┌─────────────────┐
                    │  Navegador Web  │
                    │  Chart.js       │
                    │  (Temp/Hum/LED) │
                    └─────────────────┘
```

### 7.2 Especificación de Clases/Headers del Proyecto PlatformIO

#### `config.h`
**Responsabilidad:** Único punto de verdad para constantes de hardware, radio, grupo y pines.

```cpp
#ifndef CONFIG_H
#define CONFIG_H

// --- Identidad de Grupo ---
#define GROUP_ID        "G1"

// --- Pines Hardware (TTGO ESP32 LoRa v1) ---
#define PIN_DHT         13
#define PIN_LORA_SS     18
#define PIN_LORA_RST    14
#define PIN_LORA_DIO0   26

// --- Parámetros Radio LoRa ---
#define LORA_FREQ       915E6
#define LORA_SF         7
#define LORA_BW         125E3
#define LORA_CR         5
#define LORA_PREAMBLE   8
#define LORA_SYNC_WORD  0x12
#define LORA_TX_POWER   17

// --- FreeRTOS ---
#define QUEUE_LORA_LEN  5
#define QUEUE_HTTP_LEN  10
#define STACK_SENSOR    4096
#define STACK_LORA      4096
#define STACK_WIFI      8192

// --- WiFi ---
#define WIFI_TIMEOUT_MS 10000

#endif
```

#### `types.h`
**Responsabilidad:** Definir estructuras de datos compartidas entre tareas.

```cpp
#ifndef TYPES_H
#define TYPES_H

#include <Arduino.h>

struct SensorPayload_t {
    char     group_id[4];
    float    temperature;
    float    humidity;
    uint8_t  bulb_state;
    uint16_t sequence;
    char     raw_csv[64];
};

enum class WifiState : uint8_t {
    DISCONNECTED,
    INPUT_SSID,
    INPUT_PASS,
    CONNECTING,
    CONNECTED
};

#endif
```

#### `system_init.h` / `system_init.cpp`
**Responsabilidad:** Orquestar la creación de todas las tareas y colas en el orden correcto. Será invocado desde `setup()`.

```cpp
// system_init.h
#ifndef SYSTEM_INIT_H
#define SYSTEM_INIT_H

void systemInit();  // Crea queues, semáforos y tasks

#endif
```

**Implementación esperada (esqueleto):**
```cpp
// system_init.cpp
#include "system_init.h"
#include "config.h"
#include "types.h"
#include "task_manager.h"

QueueHandle_t xQueueLoRaTx = nullptr;
QueueHandle_t xQueueHttpPost = nullptr;
SemaphoreHandle_t xSemaphoreWifiState = nullptr;

void systemInit() {
    xQueueLoRaTx    = xQueueCreate(QUEUE_LORA_LEN, sizeof(SensorPayload_t));
    xQueueHttpPost  = xQueueCreate(QUEUE_HTTP_LEN, sizeof(SensorPayload_t));
    xSemaphoreWifiState = xSemaphoreCreateMutex();
    // Las tareas se crean en task_manager.cpp
    createTasks();
}
```

#### `task_manager.h` / `task_manager.cpp`
**Responsabilidad:** Contener **todos** los `xTaskCreatePinnedToCore` con parámetros exactos.

```cpp
// task_manager.h
#ifndef TASK_MANAGER_H
#define TASK_MANAGER_H

void createTasks();

// Declaraciones de funciones de tarea (para uso interno o debug)
void vTaskSensorRead(void *pvParameters);
void vTaskLoRaTx(void *pvParameters);
void vTaskLoRaRx(void *pvParameters);
void vTaskWifiHttp(void *pvParameters);

#endif
```

**Parámetros exactos de creación (a copiar y pegar):**

```cpp
// task_manager.cpp
#include "task_manager.h"
#include "config.h"
#include "types.h"
#include "dht_manager.h"
#include "lora_manager.h"
#include "wifi_manager.h"
#include "http_poster.h"

extern QueueHandle_t xQueueLoRaTx;
extern QueueHandle_t xQueueHttpPost;

void createTasks() {
    // --- NODO EMISOR (compilado con -D NODE_EMISOR) ---
    #ifdef NODE_EMISOR
    xTaskCreatePinnedToCore(
        vTaskSensorRead,      // pvTaskCode
        "SensorRead",         // pcName
        STACK_SENSOR,         // usStackDepth
        nullptr,              // pvParameters
        tskIDLE_PRIORITY + 2, // uxPriority
        nullptr,              // pxCreatedTask
        0                     // xCoreID: Core 0
    );

    xTaskCreatePinnedToCore(
        vTaskLoRaTx,
        "LoRaTx",
        STACK_LORA,
        nullptr,
        tskIDLE_PRIORITY + 3,
        nullptr,
        1                     // xCoreID: Core 1
    );
    #endif

    // --- NODO RECEPTOR (compilado con -D NODE_RECEPTOR) ---
    #ifdef NODE_RECEPTOR
    xTaskCreatePinnedToCore(
        vTaskLoRaRx,
        "LoRaRx",
        STACK_LORA,
        nullptr,
        tskIDLE_PRIORITY + 3,
        nullptr,
        0                     // xCoreID: Core 0
    );

    xTaskCreatePinnedToCore(
        vTaskWifiHttp,
        "WifiHttp",
        STACK_WIFI,
        nullptr,
        tskIDLE_PRIORITY + 2,
        nullptr,
        1                     // xCoreID: Core 1
    );
    #endif
}
```

#### `dht_manager.h` / `dht_manager.cpp`
**Responsabilidad:** Abstraer la lectura del DHT22 y la generación del booleano aleatorio. Constructor inicia el sensor.

```cpp
// dht_manager.h
#ifndef DHT_MANAGER_H
#define DHT_MANAGER_H

#include <DHT.h>
#include "config.h"

class DHTManager {
public:
    DHTManager();
    bool begin();
    bool read(float &outTemp, float &outHum);
    uint8_t readBulbState();  // 0 o 1 aleatorio
private:
    DHT _dht;
};

// Instancia global (constructor se ejecuta antes de setup)
extern DHTManager g_dhtManager;

#endif
```

**Nota:** El constructor `DHTManager::DHTManager() : _dht(PIN_DHT, DHT22) {}` inicializa el objeto DHT. `begin()` llama a `_dht.begin()`.

#### `lora_manager.h` / `lora_manager.cpp`
**Responsabilidad:** Encapsular toda la lógica SX1276 (init, TX, RX, filtrado).

```cpp
// lora_manager.h
#ifndef LORA_MANAGER_H
#define LORA_MANAGER_H

#include <LoRa.h>
#include "types.h"

class LoRaManager {
public:
    LoRaManager();
    bool begin();                    // Inicializa radio con parámetros de config.h
    bool send(const SensorPayload_t &payload);
    bool receive(SensorPayload_t &outPayload); // Bloqueante no-busy (parsePacket)
    bool isGroupPacket(const char *rawBuffer, const char *groupId); // Filtro GROUP_ID
private:
    void buildCsv(char *buffer, size_t len, const SensorPayload_t &p);
    bool parseCsv(const char *buffer, SensorPayload_t &p);
};

extern LoRaManager g_loRaManager;

// Funciones de tarea expuestas para task_manager.cpp
void vTaskLoRaTx(void *pvParameters);
void vTaskLoRaRx(void *pvParameters);

#endif
```

**Modo TX vs RX:** Se resuelve en tiempo de compilación con `NODE_EMISOR` / `NODE_RECEPTOR`, o bien el mismo binario puede usarse cambiando una constante, pero se recomienda compilar dos firmwares separados para evitar código muerto.

**Filtrado por GROUP_ID (método `isGroupPacket`):**
```cpp
bool LoRaManager::isGroupPacket(const char *rawBuffer, const char *groupId) {
    return (strncmp(rawBuffer, groupId, strlen(groupId)) == 0 
            && rawBuffer[strlen(groupId)] == ',');
}
```

#### `wifi_manager.h` / `wifi_manager.cpp`
**Responsabilidad:** Máquina de estados no bloqueante para WiFi STA. Solicita SSID/PASS por Serial si está desconectado. Re-autentica automáticamente.

```cpp
// wifi_manager.h
#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <WiFi.h>
#include "types.h"

class WiFiManager {
public:
    WiFiManager();
    void begin();                    // Inicia en estado DISCONNECTED
    void update();                   // Debe llamarse en cada ciclo de la tarea (no bloqueante)
    bool isConnected() const;
    WifiState getState() const;
private:
    WifiState _state;
    unsigned long _stateTimer;
    String _ssid;
    String _password;
    bool _inputComplete;

    void transitionTo(WifiState newState);
    void handleDisconnected();
    void handleInputSsid();
    void handleInputPass();
    void handleConnecting();
    void handleConnected();
};

extern WiFiManager g_wifiManager;

#endif
```

**Máquina de estados (DISCONNECTED → INPUT_SSID → INPUT_PASS → CONNECTING → CONNECTED):**

| Estado | Acción | Transición |
|--------|--------|------------|
| `DISCONNECTED` | Imprime por Serial: `"WiFi desconectado. Ingrese SSID:"` | → `INPUT_SSID` |
| `INPUT_SSID` | Lee Serial hasta `\n`. Guarda en `_ssid`. | → `INPUT_PASS` |
| `INPUT_PASS` | Imprime `"Ingrese PASSWORD:"`. Lee Serial. Oculta eco con `*`. | → `CONNECTING` |
| `CONNECTING` | Llama `WiFi.begin(_ssid.c_str(), _password.c_str())`. Espera no-bloqueante con `_stateTimer`. | Si `WL_CONNECTED` → `CONNECTED`. Si timeout → `DISCONNECTED`. |
| `CONNECTED` | Monitorea `WiFi.status()`. | Si `!= WL_CONNECTED` → `DISCONNECTED` (limpia `_ssid`/`_password` opcionalmente). |

**Nota:** La función `update()` debe ejecutarse en cada iteración de `vTaskWifiHttp` con `vTaskDelay(pdMS_TO_TICKS(100))` para no saturar el CPU.

#### `http_poster.h` / `http_poster.cpp`
**Responsabilidad:** Recibir `SensorPayload_t` de la cola `xQueueHttpPost`, formatear JSON y realizar POST HTTP al servidor Flask.

```cpp
// http_poster.h
#ifndef HTTP_POSTER_H
#define HTTP_POSTER_H

#include <HTTPClient.h>
#include "types.h"

class HttpPoster {
public:
    HttpPoster();
    bool postReading(const SensorPayload_t &payload);
    void setServerUrl(const char *url);  // ej: "http://192.168.1.100:5000/api/data"
private:
    String _serverUrl;
    String buildJson(const SensorPayload_t &p);
};

extern HttpPoster g_httpPoster;

// Función de tarea expuesta
void vTaskWifiHttp(void *pvParameters);

#endif
```

**Flujo de `vTaskWifiHttp`:**
```cpp
void vTaskWifiHttp(void *pvParameters) {
    g_wifiManager.begin();
    for (;;) {
        g_wifiManager.update();  // Máquina de estados WiFi
        if (g_wifiManager.isConnected()) {
            SensorPayload_t payload;
            if (xQueueReceive(xQueueHttpPost, &payload, pdMS_TO_TICKS(100)) == pdTRUE) {
                g_httpPoster.postReading(payload);
            }
        }
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}
```

### 7.3 Especificación del Servidor Flask

#### Estructura de Carpetas
```
server/
├── app.py              # Punto de entrada Flask
├── schema.sql          # Script de creación de tablas
├── requirements.txt    # flask, gunicorn
├── static/
│   └── (vacío, dashboard se sirve desde template)
└── templates/
    └── dashboard.html  # HTML5 + Chart.js CDN
```

#### `requirements.txt`
```
Flask==3.0.0
gunicorn==21.2.0
```

### 7.4 Especificación del Dashboard

**Tecnologías:**
- HTML5 semántico
- Chart.js v4.x vía CDN (`https://cdn.jsdelivr.net/npm/chart.js`)
- JavaScript vanilla (sin frameworks pesados)
- CSS3 básico para layout responsive

**Frecuencia de actualización:** Polling cada `5000 ms` (5 segundos) vía `fetch('/api/data?limit=50&order=DESC')`.

**Tipos de gráficos:**
1. **Línea — Temperatura (°C):** Eje Y 0-50°C. Color rojo. Últimos 50 puntos.
2. **Línea — Humedad (%):** Eje Y 0-100%. Color azul. Mismo canvas o canvas separado.
3. **Indicador Booleano — Bombillo:** LED visual (círculo CSS verde/rojo) o gráfico de estado binario. Actualiza instantáneamente con el último dato.

**Layout sugerido:**
- Header: "Dashboard IoT — Grupo G1"
- Cards superiores: Temperatura actual, Humedad actual, Estado Bombillo.
- Gráficos centrales: Dos gráficos de línea (Temp vs Tiempo, Hum vs Tiempo).
- Tabla inferior: Últimas 10 lecturas con timestamps.

---

## 8. RESTRICCIONES DE CÓDIGO (OBLIGATORIAS PARA EL GENERADOR DE C++)

| Restricción | Regla Exacta | Cómo se audita |
|-------------|-------------|----------------|
| `setup()` | **≤ 5 líneas efectivas** en ambos nodos. | Conteo manual de sentencias ejecutables (no contar llaves ni comentarios). Ejemplo válido: `Serial.begin(115200); systemInit();`. |
| `loop()` | **≤ 4 líneas efectivas** en ambos nodos. | Ejemplo válido: `vTaskDelay(portMAX_DELAY);` o vacío. |
| `delay()` | **Prohibido** en `loop()`. | Búsqueda de texto `delay(` dentro de la función `loop()`. |
| Constructores | Todo objeto global debe inicializarse en su **constructor**, no en `setup()`. | Revisión de clases: `DHTManager`, `LoRaManager`, `WiFiManager`, `HttpPoster`. |
| Multitasking | Uso obligatorio de `xTaskCreatePinnedToCore` con Core diferenciado según Tarea 3. | Verificar que no existan tareas sin pin o con core incorrecto. |
| Filtrado | El receptor **NUNCA** debe procesar paquetes cuyo `GROUP_ID` != `"G1"`. | Revisar `lora_manager.cpp`: debe haber `if (!isGroupPacket(...)) continue;`. |
| WiFi | Máquina de estados no bloqueante con re-autenticación serial. | Verificar `wifi_manager.cpp`: no debe haber `while(WiFi.status() != WL_CONNECTED)` bloqueante. |

---

## 9. FIRMÁS EXACTAS PARA EL GENERADOR DE C++

A continuación, las firmas que el generador de código C++ debe respetar al pie de la letra. No debe cambiar nombres de funciones ni parámetros.

```cpp
// config.h
#define GROUP_ID        "G1"
#define PIN_DHT         13
#define PIN_LORA_SS     18
#define PIN_LORA_RST    14
#define PIN_LORA_DIO0   26
#define LORA_FREQ       915E6
#define LORA_SF         7
#define LORA_BW         125E3
#define LORA_CR         5
#define LORA_PREAMBLE   8
#define LORA_SYNC_WORD  0x12
#define LORA_TX_POWER   17
#define QUEUE_LORA_LEN  5
#define QUEUE_HTTP_LEN  10
#define STACK_SENSOR    4096
#define STACK_LORA      4096
#define STACK_WIFI      8192
#define WIFI_TIMEOUT_MS 10000

// types.h
struct SensorPayload_t {
    char     group_id[4];
    float    temperature;
    float    humidity;
    uint8_t  bulb_state;
    uint16_t sequence;
    char     raw_csv[64];
};
enum class WifiState : uint8_t {
    DISCONNECTED, INPUT_SSID, INPUT_PASS, CONNECTING, CONNECTED
};

// system_init.h
void systemInit();

// task_manager.h
void createTasks();
void vTaskSensorRead(void *pvParameters);
void vTaskLoRaTx(void *pvParameters);
void vTaskLoRaRx(void *pvParameters);
void vTaskWifiHttp(void *pvParameters);

// dht_manager.h
class DHTManager {
public:
    DHTManager();
    bool begin();
    bool read(float &outTemp, float &outHum);
    uint8_t readBulbState();
};
extern DHTManager g_dhtManager;

// lora_manager.h
class LoRaManager {
public:
    LoRaManager();
    bool begin();
    bool send(const SensorPayload_t &payload);
    bool receive(SensorPayload_t &outPayload);
    bool isGroupPacket(const char *rawBuffer, const char *groupId);
};
extern LoRaManager g_loRaManager;

// wifi_manager.h
class WiFiManager {
public:
    WiFiManager();
    void begin();
    void update();
    bool isConnected() const;
    WifiState getState() const;
};
extern WiFiManager g_wifiManager;

// http_poster.h
class HttpPoster {
public:
    HttpPoster();
    bool postReading(const SensorPayload_t &payload);
    void setServerUrl(const char *url);
};
extern HttpPoster g_httpPoster;
```

---

## 10. VALIDACIÓN FINAL — COBERTURA DE REQUISITOS DE LA GUÍA

| Requisito Guía (Página 4, 5, 6) | Estado | Dónde se cubre en este documento |
|--------------------------------|--------|----------------------------------|
| `setup()` máximo 5 líneas efectivas. | ✅ | Sección 8 (Restricciones de Código). |
| `loop()` máximo 4 líneas efectivas. | ✅ | Sección 8 (Restricciones de Código). |
| Uso obligatorio de multitasking FreeRTOS con doble núcleo diferenciado. | ✅ | Tarea 3 (Tablas de asignación de núcleos). Tarea 6 (`task_manager.h`). |
| Nodo Emisor: Core 0 = lectura sensores (DHT22 + bool aleatorio); Core 1 = TX LoRa. | ✅ | Tarea 3 (Tabla Nodo Emisor). |
| Nodo Receptor: Core 0 = RX LoRa (filtrando por ID de grupo); Core 1 = WiFi + HTTP POST. | ✅ | Tarea 3 (Tabla Nodo Receptor). |
| WiFi del receptor solicita SSID/PASS por Serial si desconectado. Re-autentica si se pierde conexión (máquina de estados no bloqueante). | ✅ | Tarea 6 (`wifi_manager.h` — especificación de 5 estados). |
| Comunicación LoRa unidireccional (emisor → receptor). | ✅ | Tarea 2 (Payload LoRa) y Tarea 3 (solo TX en emisor, solo RX en receptor). |
| Receptor filtra paquetes por ID de grupo. | ✅ | Tarea 2 (`isGroupPacket`). Tarea 6 (`lora_manager.h`). |
| Datos a enviar: temperatura (°C), humedad (%), estado booleano bombillo (1/0). | ✅ | Tarea 2 (Formato CSV y JSON). Tarea 6 (`dht_manager.h`). |
| Envío a capa de aplicación mediante POST HTTP a servidor PROPIO (NO ThingSpeak, NO Adafruit IO). | ✅ | Tarea 5 (API REST propia Flask). Tarea 2 (JSON POST). |
| Dashboard desarrollado completamente por el grupo, enlazado a base de datos. | ✅ | Tarea 5 (Dashboard HTML5/Chart.js). Tarea 4 (SQLite). Tarea 6 (Especificación servidor). |
| Uso de funciones de inicialización de objetos y constructores para reducir `setup()`. | ✅ | Tarea 6 (Todas las clases con constructores). Sección 8 (Restricciones). |
| Evaluación colectiva: integración WiFi+LoRa, recepción única de datos del grupo, envío correcto de mensajes, doble núcleo, servidor propio. | ✅ | Tarea 1 (Checklist mapeado punto a punto con rúbrica página 6). |

**VEREDICTO:** Ningún requisito de la guía ha quedado sin cubrir. Este documento es VINCULANTE para todas las IAs generadoras de código subsiguientes.

---

*Documento generado por Arquitecto de Sistemas Embebidos — Práctica 3 Seminario en TIC — USB.*
*Última actualización: 2026-05-12*
