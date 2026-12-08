#include <Arduino.h>
#include <WiFi.h>
#include "Config.h"
#include "AudioEngine.h"
#include "PatternDetector.h"
#include "MqttHandler.h"
#include "WebHandler.h"

AppConfig config;

// Audio Task running on Core 1 dedicated to I2S sampling & FFT
void audioTask(void *pvParameters) {
    Serial.printf("[Core 1] Audio Processing Task started on core %d\n", xPortGetCoreID());

    if (!audioEngine.begin(config.pin_sck, config.pin_ws, config.pin_sd)) {
        Serial.println("[Core 1] Failed to initialize AudioEngine I2S!");
    }

    while (true) {
        if (audioEngine.processBlock(config.fft_gain)) {
            AudioData data = audioEngine.getLatestData();
            patternDetector.evaluate(data, config);
        }
        // Yield briefly to prevent FreeRTOS watchdog starvation
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("\n==============================================");
    Serial.println("  ESP32-S3 Audio Spectrum & Event Analyzer   ");
    Serial.println("==============================================");

    // 1. Load persistent configuration
    if (!config.load()) {
        Serial.println("[Config] Initialized with default settings");
    } else {
        Serial.println("[Config] Settings loaded from NVS");
    }

    // 2. Start WiFi & Web Server on Core 0
    webHandler.begin(config);

    // 3. Initialize MQTT
    mqttHandler.begin();

    // 4. Start Realtime Audio & FFT Task pinned to Core 1
    xTaskCreatePinnedToCore(
        audioTask,        // Task function
        "AudioTask",      // Task name
        8192,             // Stack size (bytes)
        NULL,             // Parameter
        5,                // Priority (high)
        NULL,             // Task handle
        1                 // Pin to Core 1
    );

    Serial.println("[System] Setup complete. System running.");
}

uint32_t lastPublishTime = 0;
uint32_t lastLogTime = 0;

void loop() {
    // Core 0 handles web server, DNS, and MQTT networking
    webHandler.loop();
    mqttHandler.loop(config);

    uint32_t now = millis();

    // Cyclic publish / broadcast interval
    if (now - lastPublishTime >= config.sample_interval_ms) {
        lastPublishTime = now;

        AudioData data = audioEngine.getLatestData();

        // 1. Send live updates to connected WebSocket clients
        webHandler.broadcastData(data, patternDetector, config);

        // 2. Send JSON packet via MQTT
        mqttHandler.publishData(data, patternDetector, config);
    }

    // Periodic console log every 3 seconds
    if (now - lastLogTime >= 3000) {
        lastLogTime = now;
        AudioData data = audioEngine.getLatestData();
        Serial.printf("[Monitor] RMS: %.4f | dBFS: %5.1f | Peak: %5.0f Hz | Free Heap: %u\n",
                      data.rms, data.dbfs, data.peak_freq, ESP.getFreeHeap());
    }

    delay(2);
}
