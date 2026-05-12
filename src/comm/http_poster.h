#ifndef HTTP_POSTER_H
#define HTTP_POSTER_H

#include <HTTPClient.h>
#include "types.h"

class HttpPoster {
public:
    HttpPoster();
    void begin();
    bool postReading(const SensorPayload_t &payload);
    void setServerUrl(const char *url);
private:
    String _serverUrl;
    String buildJson(const SensorPayload_t &p);
};

extern HttpPoster g_httpPoster;

void vTaskWifiHttp(void *pvParameters);

#endif
