/*
 * main_receptor.cpp — Nodo Receptor (TTGO ESP32)
 * Compilar con: pio run -e receptor
 *
 * ADVERTENCIA: NO AGREGAR MAS LINEAS AQUI.
 * setup() <= 5 lineas efectivas | loop() <= 4 lineas efectivas.
 */

#include <Arduino.h>
#include "config.h"
#include "core/system_init.h"
#include "core/task_manager.h"
#include "comm/lora_manager.h"
#include "comm/wifi_manager.h"

void setup() {
    initSerial();
    systemInit();
    g_loRaManager.begin();
    g_wifiManager.begin();
    createTasks();
}

void loop() {
    vTaskDelete(NULL);
}
