#include "core/system_init.h"
#include "config.h"
#include "types.h"
#include "core/task_manager.h"

QueueHandle_t sensorQueue = nullptr;
QueueHandle_t httpQueue   = nullptr;

void initSerial() {
    Serial.begin(SERIAL_BAUD);
}

void systemInit() {
    sensorQueue = xQueueCreate(QUEUE_LORA_LEN, sizeof(SensorPayload_t));
    if (sensorQueue == NULL) {
        Serial.println("FATAL: sensorQueue creation failed!");
        while (1);
    }

    httpQueue = xQueueCreate(5, sizeof(SensorPayload_t));
    if (httpQueue == NULL) {
        Serial.println("FATAL: httpQueue creation failed!");
        while (1);
    }

    randomSeed(esp_random());
}
