#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include "Config.h"
#include "AudioEngine.h"
#include "PatternDetector.h"

class MqttHandler {
public:
    MqttHandler();

    void begin();
    void loop(const AppConfig& cfg);
    bool publishData(const AudioData& data, const PatternDetector& detector, const AppConfig& cfg);
    bool isConnected();

private:
    WiFiClient _wifi_client;
    PubSubClient _mqtt_client;
    uint32_t _last_reconnect_attempt;
    char _current_server[64];
    uint16_t _current_port;
    char _current_user[64];
    char _current_pass[64];
    bool _current_enabled;

    void attemptReconnect(const AppConfig& cfg);
};

extern MqttHandler mqttHandler;
