#pragma once

#include <Arduino.h>
#include <Preferences.h>

#define MAX_RULES 4
#define NUM_BANDS 8

struct RuleConfig {
    bool enabled;
    char name[32];
    uint8_t band1_idx;    // 0 to 7
    float band1_min;
    float band1_max;
    uint8_t band2_idx;    // 0 to 7
    float band2_min;
    float band2_max;
    float min_dbfs;       // e.g. -60.0 to 0.0 dBFS
    uint8_t min_hits;     // consecutive sampling cycles required to trigger
};

struct AppConfig {
    // WiFi
    char wifi_ssid[64];
    char wifi_password[64];
    char wifi_ip[32];
    char wifi_gateway[32];
    char wifi_subnet[32];
    char wifi_dns[32];
    char ap_ssid[64];
    char ap_password[64];

    // MQTT
    bool mqtt_enabled;
    char mqtt_server[64];
    uint16_t mqtt_port;
    char mqtt_user[64];
    char mqtt_pass[64];
    char mqtt_topic[128];

    // Audio & Sampling
    uint32_t sample_interval_ms; // e.g. 200 ms to 2000 ms
    int8_t pin_sck;              // default GPIO 4
    int8_t pin_ws;               // default GPIO 5
    int8_t pin_sd;               // default GPIO 6
    float fft_gain;              // multiplier for visual/magnitude scaling

    // Pattern Recognition Rules
    RuleConfig rules[MAX_RULES];

    void setDefaults() {
        strncpy(wifi_ssid, "", sizeof(wifi_ssid));
        strncpy(wifi_password, "", sizeof(wifi_password));
        strncpy(wifi_ip, "", sizeof(wifi_ip));
        strncpy(wifi_gateway, "", sizeof(wifi_gateway));
        strncpy(wifi_subnet, "255.255.255.0", sizeof(wifi_subnet));
        strncpy(wifi_dns, "", sizeof(wifi_dns));
        strncpy(ap_ssid, "ESP32-AudioSensor-AP", sizeof(ap_ssid));
        strncpy(ap_password, "12345678", sizeof(ap_password));

        mqtt_enabled = false;
        strncpy(mqtt_server, "192.168.1.100", sizeof(mqtt_server));
        mqtt_port = 1883;
        strncpy(mqtt_user, "", sizeof(mqtt_user));
        strncpy(mqtt_pass, "", sizeof(mqtt_pass));
        strncpy(mqtt_topic, "sensors/esp32mic", sizeof(mqtt_topic));

        sample_interval_ms = 300; // 300 ms sampling cycle
        pin_sck = 4;
        pin_ws = 5;
        pin_sd = 6;
        fft_gain = 1.0f;

        // Default Rule 1: Example "Waschmaschine" (low motor hum + pump/drum bands)
        rules[0].enabled = false;
        strncpy(rules[0].name, "Waschmaschine", sizeof(rules[0].name));
        rules[0].band1_idx = 1;      // Band 1: Bass (100-250 Hz)
        rules[0].band1_min = 0.05f;
        rules[0].band1_max = 1.00f;
        rules[0].band2_idx = 4;      // Band 4: High-Mid (1-2 kHz)
        rules[0].band2_min = 0.02f;
        rules[0].band2_max = 0.80f;
        rules[0].min_dbfs = -50.0f;  // At least -50 dBFS
        rules[0].min_hits = 3;       // Must be sustained for 3 consecutive cycles

        // Other rules empty by default
        for (int i = 1; i < MAX_RULES; i++) {
            rules[i].enabled = false;
            snprintf(rules[i].name, sizeof(rules[i].name), "Muster %d", i + 1);
            rules[i].band1_idx = 0;
            rules[i].band1_min = 0.0f;
            rules[i].band1_max = 1.0f;
            rules[i].band2_idx = 0;
            rules[i].band2_min = 0.0f;
            rules[i].band2_max = 1.0f;
            rules[i].min_dbfs = -60.0f;
            rules[i].min_hits = 3;
        }
    }

    bool load() {
        setDefaults();
        Preferences prefs;
        if (!prefs.begin("esp32mic", true)) {
            return false;
        }

        if (prefs.isKey("w_ssid")) prefs.getString("w_ssid", wifi_ssid, sizeof(wifi_ssid));
        if (prefs.isKey("w_pass")) prefs.getString("w_pass", wifi_password, sizeof(wifi_password));
        if (prefs.isKey("w_ip")) prefs.getString("w_ip", wifi_ip, sizeof(wifi_ip));
        if (prefs.isKey("w_gw")) prefs.getString("w_gw", wifi_gateway, sizeof(wifi_gateway));
        if (prefs.isKey("w_sub")) prefs.getString("w_sub", wifi_subnet, sizeof(wifi_subnet));
        if (prefs.isKey("w_dns")) prefs.getString("w_dns", wifi_dns, sizeof(wifi_dns));
        if (prefs.isKey("ap_ssid")) prefs.getString("ap_ssid", ap_ssid, sizeof(ap_ssid));
        if (prefs.isKey("ap_pass")) prefs.getString("ap_pass", ap_password, sizeof(ap_password));

        if (prefs.isKey("m_en")) mqtt_enabled = prefs.getBool("m_en", mqtt_enabled);
        if (prefs.isKey("m_srv")) prefs.getString("m_srv", mqtt_server, sizeof(mqtt_server));
        if (prefs.isKey("m_prt")) mqtt_port = prefs.getUShort("m_prt", mqtt_port);
        if (prefs.isKey("m_usr")) prefs.getString("m_usr", mqtt_user, sizeof(mqtt_user));
        if (prefs.isKey("m_pwd")) prefs.getString("m_pwd", mqtt_pass, sizeof(mqtt_pass));
        if (prefs.isKey("m_top")) prefs.getString("m_top", mqtt_topic, sizeof(mqtt_topic));

        sample_interval_ms = prefs.getULong("s_int", 300);
        pin_sck = prefs.getChar("p_sck", 4);
        pin_ws = prefs.getChar("p_ws", 5);
        pin_sd = prefs.getChar("p_sd", 6);
        fft_gain = prefs.getFloat("fft_gn", 1.0f);

        for (int i = 0; i < MAX_RULES; i++) {
            char key[16];
            snprintf(key, sizeof(key), "r%d_en", i);
            rules[i].enabled = prefs.getBool(key, i == 0 ? false : false);

            snprintf(key, sizeof(key), "r%d_nm", i);
            prefs.getString(key, rules[i].name, sizeof(rules[i].name));

            snprintf(key, sizeof(key), "r%d_b1", i);
            rules[i].band1_idx = prefs.getUChar(key, rules[i].band1_idx);

            snprintf(key, sizeof(key), "r%d_b1min", i);
            rules[i].band1_min = prefs.getFloat(key, rules[i].band1_min);

            snprintf(key, sizeof(key), "r%d_b1max", i);
            rules[i].band1_max = prefs.getFloat(key, rules[i].band1_max);

            snprintf(key, sizeof(key), "r%d_b2", i);
            rules[i].band2_idx = prefs.getUChar(key, rules[i].band2_idx);

            snprintf(key, sizeof(key), "r%d_b2min", i);
            rules[i].band2_min = prefs.getFloat(key, rules[i].band2_min);

            snprintf(key, sizeof(key), "r%d_b2max", i);
            rules[i].band2_max = prefs.getFloat(key, rules[i].band2_max);

            snprintf(key, sizeof(key), "r%d_dbfs", i);
            rules[i].min_dbfs = prefs.getFloat(key, rules[i].min_dbfs);

            snprintf(key, sizeof(key), "r%d_hits", i);
            rules[i].min_hits = prefs.getUChar(key, rules[i].min_hits);
        }

        prefs.end();
        return true;
    }

    void save() {
        Preferences prefs;
        if (!prefs.begin("esp32mic", false)) {
            return;
        }

        prefs.putString("w_ssid", wifi_ssid);
        prefs.putString("w_pass", wifi_password);
        prefs.putString("w_ip", wifi_ip);
        prefs.putString("w_gw", wifi_gateway);
        prefs.putString("w_sub", wifi_subnet);
        prefs.putString("w_dns", wifi_dns);
        prefs.putString("ap_ssid", ap_ssid);
        prefs.putString("ap_pass", ap_password);

        prefs.putBool("m_en", mqtt_enabled);
        prefs.putString("m_srv", mqtt_server);
        prefs.putUShort("m_prt", mqtt_port);
        prefs.putString("m_usr", mqtt_user);
        prefs.putString("m_pwd", mqtt_pass);
        prefs.putString("m_top", mqtt_topic);

        prefs.putULong("s_int", sample_interval_ms);
        prefs.putChar("p_sck", pin_sck);
        prefs.putChar("p_ws", pin_ws);
        prefs.putChar("p_sd", pin_sd);
        prefs.putFloat("fft_gn", fft_gain);

        for (int i = 0; i < MAX_RULES; i++) {
            char key[16];
            snprintf(key, sizeof(key), "r%d_en", i);
            prefs.putBool(key, rules[i].enabled);

            snprintf(key, sizeof(key), "r%d_nm", i);
            prefs.putString(key, rules[i].name);

            snprintf(key, sizeof(key), "r%d_b1", i);
            prefs.putUChar(key, rules[i].band1_idx);

            snprintf(key, sizeof(key), "r%d_b1min", i);
            prefs.putFloat(key, rules[i].band1_min);

            snprintf(key, sizeof(key), "r%d_b1max", i);
            prefs.putFloat(key, rules[i].band1_max);

            snprintf(key, sizeof(key), "r%d_b2", i);
            prefs.putUChar(key, rules[i].band2_idx);

            snprintf(key, sizeof(key), "r%d_b2min", i);
            prefs.putFloat(key, rules[i].band2_min);

            snprintf(key, sizeof(key), "r%d_b2max", i);
            prefs.putFloat(key, rules[i].band2_max);

            snprintf(key, sizeof(key), "r%d_dbfs", i);
            prefs.putFloat(key, rules[i].min_dbfs);

            snprintf(key, sizeof(key), "r%d_hits", i);
            prefs.putUChar(key, rules[i].min_hits);
        }

        prefs.end();
    }
};

extern AppConfig config;
