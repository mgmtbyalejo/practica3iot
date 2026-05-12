#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "comm/http_poster.h"
#include "config.h"
#include "types.h"

HttpPoster g_httpPoster;

HttpPoster::HttpPoster() : _serverUrl(SERVER_URL) {}

void HttpPoster::begin() {}

bool HttpPoster::postReading(const SensorPayload_t &data) {
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("HTTP: No WiFi, skip");
        return false;
    }

    HTTPClient http;
    http.begin(_serverUrl);
    http.addHeader("Content-Type", "application/json");

    JsonDocument doc;
    doc["group_id"]    = data.group_id;
    doc["temperature"] = data.temperature;
    doc["humidity"]    = data.humidity;
    doc["bulb_state"]  = data.bulb_state ? 1 : 0;
    doc["seq"]         = 0;

    String jsonPayload;
    serializeJson(doc, jsonPayload);

    Serial.print("HTTP POST: ");
    Serial.println(jsonPayload);

    int httpCode = http.POST(jsonPayload);
    bool success = (httpCode == 200 || httpCode == 201);

    if (success) {
        Serial.println("HTTP: OK");
    } else {
        Serial.print("HTTP: FAIL code ");
        Serial.println(httpCode);
    }

    http.end();
    return success;
}

void HttpPoster::setServerUrl(const char *url) {
    _serverUrl = String(url);
}

String HttpPoster::buildJson(const SensorPayload_t &p) {
    return "{}";
}
