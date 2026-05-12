#ifndef LORA_MANAGER_H
#define LORA_MANAGER_H

#include <LoRa.h>
#include "types.h"

class LoRaManager {
public:
    LoRaManager();
    bool begin();
    int  parsePacket();
    bool send(const SensorPayload_t &payload);
    bool receive(SensorPayload_t &outPayload);
    bool isGroupPacket(const char *rawBuffer, const char *groupId);
private:
    void buildCsv(char *buffer, size_t len, const SensorPayload_t &p);
    bool parseCsv(const char *buffer, SensorPayload_t &p);
};

extern LoRaManager g_loRaManager;

void vTaskLoRaTx(void *pvParameters);
void vTaskLoRaRx(void *pvParameters);

#endif
