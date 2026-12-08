#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>
#include "Config.h"
#include "AudioEngine.h"

struct PatternResult {
    bool active[MAX_RULES];
    uint8_t hit_count[MAX_RULES];
};

class PatternDetector {
public:
    PatternDetector();

    // Evaluate rules on the new audio data
    void evaluate(const AudioData& data, const AppConfig& cfg);

    // Get current evaluation results
    PatternResult getResult() const;

    // Helper to write JSON "events" object
    void toJson(JsonObject& obj, const AppConfig& cfg) const;

private:
    PatternResult _result;
};

extern PatternDetector patternDetector;
