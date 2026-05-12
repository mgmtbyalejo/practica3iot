#include "sensors/dht_manager.h"
#include "config.h"
#include "types.h"

DHTManager g_dhtManager;

DHTManager::DHTManager() : _dht(PIN_DHT, DHT_TYPE) {}

bool DHTManager::begin() {
    _dht.begin();
    return true;
}

bool DHTManager::read(float &outTemp, float &outHum) {
    outTemp = _dht.readTemperature();
    outHum  = _dht.readHumidity();
    if (isnan(outTemp) || isnan(outHum)) {
        return false;
    }
    return true;
}

uint8_t DHTManager::readBulbState() {
    return (random(0, 2) == 1) ? 1 : 0;
}
