#ifndef DHT_MANAGER_H
#define DHT_MANAGER_H

#include <DHT.h>
#include "config.h"

class DHTManager {
public:
    DHTManager();
    bool begin();
    bool read(float &outTemp, float &outHum);
    uint8_t readBulbState();
private:
    DHT _dht;
};

extern DHTManager g_dhtManager;

#endif
