#include "core/task_manager.h"
#include "config.h"
#include "types.h"
#include "sensors/dht_manager.h"
#include "comm/lora_manager.h"
#include "comm/wifi_manager.h"
#include "comm/http_poster.h"

extern DHTManager g_dhtManager;
extern LoRaManager g_loRaManager;

void createTasks() {
#ifdef NODE_EMISOR
    xTaskCreatePinnedToCore(
        vTaskSensorRead,
        "SensorRead",
        TASK_STACK_SIZE,
        NULL,
        TASK_PRIORITY_SENSOR,
        NULL,
        0
    );

    xTaskCreatePinnedToCore(
        vTaskLoRaTx,
        "LoRaTx",
        TASK_STACK_SIZE,
        NULL,
        TASK_PRIORITY_LORA,
        NULL,
        1
    );
#endif

#ifdef NODE_RECEPTOR
    xTaskCreatePinnedToCore(
        vTaskLoRaRx,
        "LoRaRx",
        STACK_LORA,
        NULL,
        TASK_PRIORITY_LORA_RX,
        NULL,
        0
    );

    xTaskCreatePinnedToCore(
        vTaskWifiHttp,
        "WifiHttp",
        STACK_WIFI,
        NULL,
        TASK_PRIORITY_WIFI_HTTP,
        NULL,
        1
    );
#endif
}

#ifdef NODE_EMISOR
void vTaskSensorRead(void *pvParameters) {
    SensorPayload_t payload;
    strncpy(payload.group_id, GROUP_ID, sizeof(payload.group_id));

    for (;;) {
        float temp, hum;
        if (g_dhtManager.read(temp, hum)) {
            payload.temperature = temp;
            payload.humidity    = hum;
            payload.bulb_state  = g_dhtManager.readBulbState();
            xQueueSend(sensorQueue, &payload, portMAX_DELAY);
        } else {
            Serial.println("DHT read failed");
        }
        vTaskDelay(pdMS_TO_TICKS(DELAY_SENSOR_MS));
    }
}

void vTaskLoRaTx(void *pvParameters) {
    SensorPayload_t payload;
    for (;;) {
        if (xQueueReceive(sensorQueue, &payload, portMAX_DELAY) == pdTRUE) {
            g_loRaManager.send(payload);
        }
    }
}
#endif

#ifdef NODE_RECEPTOR
void vTaskLoRaRx(void *pvParameters) {
    SensorPayload_t payload;
    for (;;) {
        if (g_loRaManager.receive(payload)) {
            if (xQueueSend(httpQueue, &payload, portMAX_DELAY) != pdTRUE) {
                Serial.println("LoRa RX: httpQueue llena, paquete perdido");
            } else {
                Serial.println("LoRa RX: Enviado a httpQueue");
            }
        }
        vTaskDelay(pdMS_TO_TICKS(DELAY_LORA_RX_MS));
    }
}

void vTaskWifiHttp(void *pvParameters) {
    g_httpPoster.begin();
    for (;;) {
        g_wifiManager.update();
        if (g_wifiManager.isConnected()) {
            SensorPayload_t payload;
            if (xQueueReceive(httpQueue, &payload, 0) == pdTRUE) {
                g_httpPoster.postReading(payload);
            }
        }
        vTaskDelay(pdMS_TO_TICKS(DELAY_WIFI_HTTP_MS));
    }
}
#endif
