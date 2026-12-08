#include "MqttHandler.h"

MqttHandler mqttHandler;

MqttHandler::MqttHandler()
    : _mqtt_client(_wifi_client),
      _last_reconnect_attempt(0),
      _current_port(0),
      _current_enabled(false)
{
    _current_server[0] = '\0';
    _current_user[0] = '\0';
    _current_pass[0] = '\0';
}

void MqttHandler::begin() {
    _mqtt_client.setBufferSize(1024);
    _wifi_client.setTimeout(2); // 2 second network timeout to avoid blocking
}

bool MqttHandler::isConnected() {
    return _mqtt_client.connected();
}

void MqttHandler::loop(const AppConfig& cfg) {
    if (!cfg.mqtt_enabled || WiFi.status() != WL_CONNECTED) {
        if (_mqtt_client.connected()) {
            _mqtt_client.disconnect();
        }
        return;
    }

    if (strlen(cfg.mqtt_server) == 0) {
        return;
    }

    // Detect runtime configuration changes
    bool changed = (strcmp(_current_server, cfg.mqtt_server) != 0) ||
                   (_current_port != cfg.mqtt_port) ||
                   (strcmp(_current_user, cfg.mqtt_user) != 0) ||
                   (strcmp(_current_pass, cfg.mqtt_pass) != 0) ||
                   (_current_enabled != cfg.mqtt_enabled);

    if (changed) {
        strncpy(_current_server, cfg.mqtt_server, sizeof(_current_server));
        _current_port = cfg.mqtt_port;
        strncpy(_current_user, cfg.mqtt_user, sizeof(_current_user));
        strncpy(_current_pass, cfg.mqtt_pass, sizeof(_current_pass));
        _current_enabled = cfg.mqtt_enabled;

        if (_mqtt_client.connected()) {
            _mqtt_client.disconnect();
        }
        _mqtt_client.setServer(cfg.mqtt_server, cfg.mqtt_port);
        _last_reconnect_attempt = 0; // Trigger reconnect immediately
        Serial.printf("[MQTT] Configuration changed: Broker %s:%u\n", cfg.mqtt_server, cfg.mqtt_port);
    }

    if (!_mqtt_client.connected()) {
        uint32_t now = millis();
        if (now - _last_reconnect_attempt > 5000) {
            _last_reconnect_attempt = now;
            attemptReconnect(cfg);
        }
    } else {
        _mqtt_client.loop();
    }
}

void MqttHandler::attemptReconnect(const AppConfig& cfg) {
    String clientId = "ESP32-Audio-" + WiFi.macAddress();
    clientId.replace(":", "");

    bool connected = false;
    if (strlen(cfg.mqtt_user) > 0) {
        connected = _mqtt_client.connect(clientId.c_str(), cfg.mqtt_user, cfg.mqtt_pass);
    } else {
        connected = _mqtt_client.connect(clientId.c_str());
    }

    if (connected) {
        Serial.printf("[MQTT] Connected to broker %s:%d\n", cfg.mqtt_server, cfg.mqtt_port);
    } else {
        Serial.printf("[MQTT] Reconnect failed, rc=%d. Will retry in 5s\n", _mqtt_client.state());
    }
}

bool MqttHandler::publishData(const AudioData& data, const PatternDetector& detector, const AppConfig& cfg) {
    if (!cfg.mqtt_enabled || !_mqtt_client.connected() || strlen(cfg.mqtt_topic) == 0) {
        return false;
    }

    JsonDocument doc;
    doc["uptime_s"] = millis() / 1000;
    doc["rms"] = serialized(String(data.rms, 4));
    doc["dbfs"] = serialized(String(data.dbfs, 1));
    doc["peak_freq_hz"] = serialized(String(data.peak_freq, 1));
    doc["peak_mag"] = serialized(String(data.peak_magnitude, 2));

    // Flat band values (indexed band_0 to band_7)
    doc["band_0"] = serialized(String(data.bands[0], 3));
    doc["band_1"] = serialized(String(data.bands[1], 3));
    doc["band_2"] = serialized(String(data.bands[2], 3));
    doc["band_3"] = serialized(String(data.bands[3], 3));
    doc["band_4"] = serialized(String(data.bands[4], 3));
    doc["band_5"] = serialized(String(data.bands[5], 3));
    doc["band_6"] = serialized(String(data.bands[6], 3));
    doc["band_7"] = serialized(String(data.bands[7], 3));

    // Flat named bands
    doc["band_sub_bass"] = serialized(String(data.bands[0], 3));
    doc["band_bass"] = serialized(String(data.bands[1], 3));
    doc["band_low_mid"] = serialized(String(data.bands[2], 3));
    doc["band_mid"] = serialized(String(data.bands[3], 3));
    doc["band_high_mid"] = serialized(String(data.bands[4], 3));
    doc["band_presence"] = serialized(String(data.bands[5], 3));
    doc["band_high"] = serialized(String(data.bands[6], 3));
    doc["band_brilliance"] = serialized(String(data.bands[7], 3));

    // Flat event flags from PatternDetector
    PatternResult result = detector.getResult();
    for (int i = 0; i < MAX_RULES; i++) {
        if (cfg.rules[i].enabled && strlen(cfg.rules[i].name) > 0) {
            doc[cfg.rules[i].name] = result.active[i];
        }
    }

    char buffer[1024];
    size_t len = serializeJson(doc, buffer, sizeof(buffer));

    return _mqtt_client.publish(cfg.mqtt_topic, (const uint8_t*)buffer, len, false);
}
