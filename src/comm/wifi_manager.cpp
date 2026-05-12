#include "comm/wifi_manager.h"
#include "config.h"
#include "types.h"

WiFiManager g_wifiManager;

WiFiManager::WiFiManager()
    : _state(WifiState::DISCONNECTED)
    , _stateTimer(0)
    , _inputComplete(false)
{}

void WiFiManager::begin() {
    WiFi.mode(WIFI_STA);
    transitionTo(WifiState::DISCONNECTED);
}

void WiFiManager::update() {
    switch (_state) {
        case WifiState::DISCONNECTED:   handleDisconnected();   break;
        case WifiState::INPUT_SSID:     handleInputSsid();      break;
        case WifiState::INPUT_PASS:     handleInputPass();      break;
        case WifiState::CONNECTING:     handleConnecting();     break;
        case WifiState::CONNECTED:      handleConnected();      break;
    }
}

bool WiFiManager::isConnected() const {
    return _state == WifiState::CONNECTED;
}

WifiState WiFiManager::getState() const {
    return _state;
}

void WiFiManager::transitionTo(WifiState newState) {
    _state = newState;
}

void WiFiManager::handleDisconnected() {
    if (_ssid.length() == 0) {
        Serial.println("[WiFi] Estado: DISCONNECTED. Ingrese SSID:");
        _stateTimer = millis();
    }
    if (Serial.available() > 0) {
        _ssid = Serial.readStringUntil('\n');
        _ssid.trim();
        if (_ssid.length() > 0) {
            Serial.print("[WiFi] SSID recibido: ");
            Serial.println(_ssid);
            _password = "";
            transitionTo(WifiState::INPUT_PASS);
        }
    }
}

void WiFiManager::handleInputSsid() {
    handleDisconnected();
}

void WiFiManager::handleInputPass() {
    if (_password.length() == 0) {
        Serial.println("[WiFi] Ingrese PASSWORD:");
        _stateTimer = millis();
    }
    if (Serial.available() > 0) {
        _password = Serial.readStringUntil('\n');
        _password.trim();
        if (_password.length() > 0) {
            Serial.println("[WiFi] PASS recibido. Conectando...");
            WiFi.begin(_ssid.c_str(), _password.c_str());
            _stateTimer = millis();
            transitionTo(WifiState::CONNECTING);
        }
    }
}

void WiFiManager::handleConnecting() {
    if (WiFi.status() == WL_CONNECTED) {
        Serial.print("[WiFi] Conectado. IP: ");
        Serial.println(WiFi.localIP());
        transitionTo(WifiState::CONNECTED);
    } else if (millis() - _stateTimer > WIFI_CONNECT_TIMEOUT_MS) {
        Serial.println("[WiFi] Timeout. Reintentando...");
        WiFi.disconnect();
        _ssid = "";
        _password = "";
        transitionTo(WifiState::DISCONNECTED);
    }
}

void WiFiManager::handleConnected() {
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("[WiFi] Desconectado!");
        WiFi.disconnect();
        _ssid = "";
        _password = "";
        transitionTo(WifiState::DISCONNECTED);
    }
}
