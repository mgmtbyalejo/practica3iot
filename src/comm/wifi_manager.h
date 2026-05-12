#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <WiFi.h>
#include "types.h"

class WiFiManager {
public:
    WiFiManager();
    void begin();
    void update();
    bool isConnected() const;
    WifiState getState() const;
private:
    WifiState _state;
    unsigned long _stateTimer;
    String _ssid;
    String _password;
    bool _inputComplete;

    void transitionTo(WifiState newState);
    void handleDisconnected();
    void handleInputSsid();
    void handleInputPass();
    void handleConnecting();
    void handleConnected();
};

extern WiFiManager g_wifiManager;

#endif
