#include "PatternDetector.h"

PatternDetector patternDetector;

PatternDetector::PatternDetector() {
    for (int i = 0; i < MAX_RULES; i++) {
        _result.active[i] = false;
        _result.hit_count[i] = 0;
    }
}

void PatternDetector::evaluate(const AudioData& data, const AppConfig& cfg) {
    for (int i = 0; i < MAX_RULES; i++) {
        const RuleConfig& r = cfg.rules[i];
        if (!r.enabled) {
            _result.active[i] = false;
            _result.hit_count[i] = 0;
            continue;
        }

        // Validate band indices
        uint8_t b1 = r.band1_idx < NUM_AUDIO_BANDS ? r.band1_idx : 0;
        uint8_t b2 = r.band2_idx < NUM_AUDIO_BANDS ? r.band2_idx : 0;

        float val1 = data.bands[b1];
        float val2 = data.bands[b2];

        bool match_dbfs = (data.dbfs >= r.min_dbfs);
        bool match_band1 = (val1 >= r.band1_min && val1 <= r.band1_max);
        bool match_band2 = (val2 >= r.band2_min && val2 <= r.band2_max);

        bool condition_met = match_dbfs && match_band1 && match_band2;

        if (condition_met) {
            if (_result.hit_count[i] < (r.min_hits + 5)) {
                _result.hit_count[i]++;
            }
            if (_result.hit_count[i] >= r.min_hits) {
                _result.active[i] = true;
            }
        } else {
            if (_result.hit_count[i] > 0) {
                _result.hit_count[i]--;
            }
            if (_result.hit_count[i] == 0) {
                _result.active[i] = false;
            }
        }
    }
}

PatternResult PatternDetector::getResult() const {
    return _result;
}

void PatternDetector::toJson(JsonObject& obj, const AppConfig& cfg) const {
    for (int i = 0; i < MAX_RULES; i++) {
        if (cfg.rules[i].enabled) {
            obj[cfg.rules[i].name] = _result.active[i];
        }
    }
}
