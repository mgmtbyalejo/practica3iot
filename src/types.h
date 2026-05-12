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

extern QueueHandle_t sensorQueue;
extern QueueHandle_t httpQueue;

#endif
