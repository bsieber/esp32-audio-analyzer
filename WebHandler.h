#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <AsyncTCP.h>
#include <DNSServer.h>
#include <ArduinoJson.h>
#include "Config.h"
#include "AudioEngine.h"
#include "PatternDetector.h"

class WebHandler {
public:
    WebHandler();

    void begin(AppConfig& cfg);
    void loop();
    void broadcastData(const AudioData& data, const PatternDetector& detector, const AppConfig& cfg);

    bool isApMode() const { return _is_ap_mode; }

private:
    AsyncWebServer _server;
    AsyncWebSocket _ws;
    DNSServer _dns_server;
    bool _is_ap_mode;
    uint32_t _last_ws_broadcast;

    void setupRoutes();
    void onWsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len);
};

extern WebHandler webHandler;
