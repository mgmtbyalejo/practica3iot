/*
 * main_emisor.cpp — Nodo Emisor (TTGO ESP32)
 * Compilar con: pio run -e emisor
 *
 * ADVERTENCIA: NO AGREGAR MAS LINEAS AQUI.
 * setup() <= 5 lineas efectivas | loop() <= 4 lineas efectivas.
 */

#include <Arduino.h>
#include "config.h"
#include "types.h"
#include "core/system_init.h"
#include "core/task_manager.h"
#include "sensors/dht_manager.h"
#include "comm/lora_manager.h"

void setup() {
    initSerial();
    systemInit();
    g_dhtManager.begin();
    g_loRaManager.begin();
    createTasks();
}

void loop() {
    vTaskDelete(NULL);
}
