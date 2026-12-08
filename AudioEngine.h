#pragma once

#include <Arduino.h>
#include <driver/i2s_std.h>
#include <arduinoFFT.h>
#include "Config.h"

#define AUDIO_SAMPLE_RATE 16000
#define FFT_SAMPLES 512
#define NUM_AUDIO_BANDS 8

struct AudioBandInfo {
    const char* name;
    uint16_t min_freq;
    uint16_t max_freq;
    uint16_t start_bin;
    uint16_t end_bin;
};

struct AudioData {
    float rms;                     // Linear RMS (0.0 to ~1.0)
    float dbfs;                    // dBFS (-90.0 to 0.0 dB)
    float peak_freq;               // Peak frequency in Hz
    float peak_magnitude;          // Magnitude of peak
    float bands[NUM_AUDIO_BANDS];  // Aggregated band magnitudes (0.0 to 1.0+)
    uint32_t sample_timestamp;     // millis() when sample was taken
};

class AudioEngine {
public:
    AudioEngine();
    ~AudioEngine();

    bool begin(int8_t pin_sck, int8_t pin_ws, int8_t pin_sd);
    void end();

    // Process one block of audio samples: DMA read -> DC filter -> RMS -> Hann -> FFT -> Bands
    bool processBlock(float gain = 1.0f);

    // Thread-safe copy of latest computed data
    AudioData getLatestData();

    static const AudioBandInfo BANDS_INFO[NUM_AUDIO_BANDS];

private:
    i2s_chan_handle_t _rx_handle;
    bool _is_running;

    // Buffers
    int32_t _raw_samples[FFT_SAMPLES];
    float _vReal[FFT_SAMPLES];
    float _vImag[FFT_SAMPLES];

    // DC Blocker filter states
    float _dc_x_prev;
    float _dc_y_prev;

    // Latest computed audio data
    AudioData _latest_data;
    SemaphoreHandle_t _data_mutex;

    // FFT object
    ArduinoFFT<float> _fft;
};

extern AudioEngine audioEngine;
