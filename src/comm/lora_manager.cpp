#include "comm/lora_manager.h"
#include "config.h"
#include "types.h"

LoRaManager g_loRaManager;

LoRaManager::LoRaManager() {}

bool LoRaManager::begin() {
    LoRa.setPins(PIN_LORA_SS, PIN_LORA_RST, PIN_LORA_DIO0);
    if (!LoRa.begin(LORA_FREQ)) {
        Serial.println("LoRa init failed!");
        while (1);
    }
    LoRa.setSpreadingFactor(LORA_SF);
    LoRa.setSignalBandwidth(LORA_BW);
    LoRa.setTxPower(LORA_TX_POWER);
    Serial.println("LoRa init OK");
    return true;
}

int LoRaManager::parsePacket() {
    return LoRa.parsePacket();
}

void LoRaManager::buildCsv(char *buffer, size_t len, const SensorPayload_t &p) {
    snprintf(buffer, len, "%s,%.2f,%.2f,%d",
             p.group_id, p.temperature, p.humidity, p.bulb_state ? 1 : 0);
}

bool LoRaManager::send(const SensorPayload_t &payload) {
    char buffer[64];
    buildCsv(buffer, sizeof(buffer), payload);
    LoRa.beginPacket();
    LoRa.print(buffer);
    bool result = LoRa.endPacket();
    Serial.print("LoRa TX: ");
    Serial.println(buffer);
    return result;
}

bool LoRaManager::receive(SensorPayload_t &outPayload) {
    int packetSize = parsePacket();
    if (packetSize == 0) return false;

    char buffer[64];
    int idx = 0;
    while (LoRa.available() && idx < (int)sizeof(buffer) - 1) {
        buffer[idx++] = (char)LoRa.read();
    }
    buffer[idx] = '\0';

    Serial.print("LoRa RX raw: ");
    Serial.println(buffer);

    if (!isGroupPacket(buffer, GROUP_ID)) {
        Serial.println("LoRa RX: Paquete descartado (grupo diferente)");
        return false;
    }

    return parseCsv(buffer, outPayload);
}

bool LoRaManager::isGroupPacket(const char *rawBuffer, const char *groupId) {
    size_t gidLen = strlen(groupId);
    return (strncmp(rawBuffer, groupId, gidLen) == 0 && rawBuffer[gidLen] == ',');
}

bool LoRaManager::parseCsv(const char *buffer, SensorPayload_t &p) {
    int bulbInt = 0;
    int parsed = sscanf(buffer, "%3[^,],%f,%f,%d",
                        p.group_id, &p.temperature, &p.humidity, &bulbInt);
    if (parsed != 4) return false;
    p.bulb_state = (bulbInt == 1) ? 1 : 0;
    return true;
}
