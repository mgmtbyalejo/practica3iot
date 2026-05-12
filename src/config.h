#ifndef CONFIG_H
#define CONFIG_H

// --- Identidad de Grupo ---
#define GROUP_ID        "G1"

// --- Serial ---
#define SERIAL_BAUD     115200

// --- DHT22 ---
#define PIN_DHT         13
#define DHT_TYPE        DHT22

// --- Pines Hardware (TTGO ESP32 LoRa v1 / SX1276) ---
#define PIN_LORA_SS     18
#define PIN_LORA_RST    14
#define PIN_LORA_DIO0   26
#define LORA_SCK         5
#define LORA_MISO       19
#define LORA_MOSI       27

// --- Parametros Radio LoRa ---
#define LORA_FREQ       915E6
#define LORA_BAND       915E6
#define LORA_SF          7
#define LORA_BW         125E3
#define LORA_CR          5
#define LORA_PREAMBLE    8
#define LORA_SYNC_WORD   0x12
#define LORA_TX_POWER   20

// --- FreeRTOS ---
#define QUEUE_LORA_LEN   5
#define QUEUE_HTTP_LEN  10
#define STACK_SENSOR   4096
#define STACK_LORA     4096
#define STACK_WIFI     8192
#define TASK_STACK_SIZE 4096
#define TASK_PRIORITY_SENSOR  1
#define TASK_PRIORITY_LORA    2

// --- Timing ---
#define DELAY_SENSOR_MS  5000

// --- WiFi ---
#define WIFI_TIMEOUT_MS         10000
#define WIFI_CONNECT_TIMEOUT_MS 10000
#define WIFI_RECONNECT_DELAY_MS 5000

// --- HTTP Server ---
// CAMBIAR ESTA IP A LA IP DE TU LAPTOP EN LA RED DEL LABORATORIO
// IP actual del servidor: 192.168.1.9 (verificar con ipconfig si cambia)
#define SERVER_URL "http://192.168.1.9:5000/api/data"

// --- FreeRTOS Receptor ---
#define TASK_PRIORITY_LORA_RX  2
#define TASK_PRIORITY_WIFI_HTTP 1
#define DELAY_WIFI_HTTP_MS 100
#define DELAY_LORA_RX_MS  100

#endif
