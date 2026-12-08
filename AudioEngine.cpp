#include "AudioEngine.h"
#include <math.h>

const AudioBandInfo AudioEngine::BANDS_INFO[NUM_AUDIO_BANDS] = {
    {"Sub-Bass",   20,   100,   1,   3},  // 31.25 Hz - 93.75 Hz
    {"Bass",      100,   250,   4,   8},  // 125 Hz - 250 Hz
    {"Low-Mid",   250,   500,   9,  16},  // 281 Hz - 500 Hz
    {"Mid",       500,  1000,  17,  32},  // 531 Hz - 1000 Hz
    {"High-Mid", 1000,  2000,  33,  64},  // 1031 Hz - 2000 Hz
    {"Presence", 2000,  4000,  65, 128},  // 2031 Hz - 4000 Hz
    {"High",     4000,  6000, 129, 192},  // 4031 Hz - 6000 Hz
    {"Brilliance",6000, 8000, 193, 255}   // 6031 Hz - 7968 Hz
};

AudioEngine audioEngine;

AudioEngine::AudioEngine()
    : _rx_handle(NULL),
      _is_running(false),
      _dc_x_prev(0.0f),
      _dc_y_prev(0.0f),
      _data_mutex(NULL),
      _fft(_vReal, _vImag, FFT_SAMPLES, (float)AUDIO_SAMPLE_RATE)
{
    memset(&_latest_data, 0, sizeof(_latest_data));
    _latest_data.dbfs = -90.0f;
    _data_mutex = xSemaphoreCreateMutex();
}

AudioEngine::~AudioEngine() {
    end();
    if (_data_mutex) {
        vSemaphoreDelete(_data_mutex);
    }
}

bool AudioEngine::begin(int8_t pin_sck, int8_t pin_ws, int8_t pin_sd) {
    if (_is_running) {
        end();
    }

    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    chan_cfg.dma_desc_num = 4;
    chan_cfg.dma_frame_num = FFT_SAMPLES;

    esp_err_t err = i2s_new_channel(&chan_cfg, NULL, &_rx_handle);
    if (err != ESP_OK) {
        Serial.printf("[AudioEngine] Error creating I2S channel: 0x%x\n", err);
        return false;
    }

    i2s_std_config_t std_cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(AUDIO_SAMPLE_RATE),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_MONO),
        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED,
            .bclk = (gpio_num_t)pin_sck,
            .ws   = (gpio_num_t)pin_ws,
            .dout = I2S_GPIO_UNUSED,
            .din  = (gpio_num_t)pin_sd,
            .invert_flags = {
                .mclk_inv = false,
                .bclk_inv = false,
                .ws_inv   = false,
            },
        },
    };
    std_cfg.slot_cfg.slot_mask = I2S_STD_SLOT_LEFT;

    err = i2s_channel_init_std_mode(_rx_handle, &std_cfg);
    if (err != ESP_OK) {
        Serial.printf("[AudioEngine] Error initializing I2S std mode: 0x%x\n", err);
        i2s_del_channel(_rx_handle);
        _rx_handle = NULL;
        return false;
    }

    err = i2s_channel_enable(_rx_handle);
    if (err != ESP_OK) {
        Serial.printf("[AudioEngine] Error enabling I2S channel: 0x%x\n", err);
        i2s_del_channel(_rx_handle);
        _rx_handle = NULL;
        return false;
    }

    _is_running = true;
    Serial.printf("[AudioEngine] I2S started on SCK=%d, WS=%d, SD=%d, Rate=%d Hz\n",
                  pin_sck, pin_ws, pin_sd, AUDIO_SAMPLE_RATE);
    return true;
}

void AudioEngine::end() {
    if (_is_running && _rx_handle != NULL) {
        i2s_channel_disable(_rx_handle);
        i2s_del_channel(_rx_handle);
        _rx_handle = NULL;
        _is_running = false;
        Serial.println("[AudioEngine] I2S stopped");
    }
}

bool AudioEngine::processBlock(float gain) {
    if (!_is_running || _rx_handle == NULL) {
        return false;
    }

    size_t bytes_read = 0;
    esp_err_t err = i2s_channel_read(_rx_handle, _raw_samples, sizeof(_raw_samples), &bytes_read, pdMS_TO_TICKS(100));
    if (err != ESP_OK || bytes_read < sizeof(_raw_samples)) {
        return false;
    }

    // Convert raw 24-in-32 bit samples to normalized float [-1.0, 1.0], apply DC-Blocker and calculate RMS
    float sum_sq = 0.0f;
    const float norm_factor = 1.0f / 8388608.0f; // 2^23
    const float alpha = 0.995f; // DC-Blocker pole coefficient

    for (int i = 0; i < FFT_SAMPLES; i++) {
        // INMP441 MSB-aligned 24-bit audio inside 32-bit slot
        int32_t s24 = _raw_samples[i] >> 8;
        float x = (float)s24 * norm_factor;

        // IIR DC-Blocker filter: y[n] = x[n] - x[n-1] + alpha * y[n-1]
        float y = x - _dc_x_prev + (alpha * _dc_y_prev);
        _dc_x_prev = x;
        _dc_y_prev = y;

        sum_sq += (y * y);

        _vReal[i] = y;
        _vImag[i] = 0.0f;
    }

    // Calculate RMS and dBFS
    float rms = sqrtf(sum_sq / (float)FFT_SAMPLES);
    float dbfs = 20.0f * log10f(rms > 1e-5f ? rms : 1e-5f);
    if (dbfs < -90.0f) dbfs = -90.0f;
    if (dbfs > 0.0f)   dbfs = 0.0f;

    // Hann Windowing & FFT
    _fft.windowing(FFTWindow::Hann, FFTDirection::Forward);
    _fft.compute(FFTDirection::Forward);
    _fft.complexToMagnitude();

    // Scale factor to normalize FFT magnitude
    // For Hann window and FFT size N, dividing by (N / 2) scales sine magnitude to 1.0
    float fft_scale = (2.0f / (float)FFT_SAMPLES) * gain;

    // Aggregate into 8 Frequency Bands and find peak
    float temp_bands[NUM_AUDIO_BANDS] = {0};
    float peak_val = 0.0f;
    uint16_t peak_bin = 1;

    for (int b = 0; b < NUM_AUDIO_BANDS; b++) {
        float band_sum = 0.0f;
        uint16_t count = (BANDS_INFO[b].end_bin - BANDS_INFO[b].start_bin) + 1;
        for (uint16_t bin = BANDS_INFO[b].start_bin; bin <= BANDS_INFO[b].end_bin; bin++) {
            float mag = _vReal[bin] * fft_scale;
            band_sum += mag;
            if (mag > peak_val) {
                peak_val = mag;
                peak_bin = bin;
            }
        }
        temp_bands[b] = band_sum / (float)count;
    }

    float bin_width = (float)AUDIO_SAMPLE_RATE / (float)FFT_SAMPLES; // 31.25 Hz
    float peak_freq = (float)peak_bin * bin_width;

    // Thread-safe update of latest data
    if (xSemaphoreTake(_data_mutex, pdMS_TO_TICKS(10)) == pdTRUE) {
        _latest_data.rms = rms;
        _latest_data.dbfs = dbfs;
        _latest_data.peak_freq = peak_freq;
        _latest_data.peak_magnitude = peak_val;
        for (int b = 0; b < NUM_AUDIO_BANDS; b++) {
            _latest_data.bands[b] = temp_bands[b];
        }
        _latest_data.sample_timestamp = millis();
        xSemaphoreGive(_data_mutex);
    }

    return true;
}

AudioData AudioEngine::getLatestData() {
    AudioData copy;
    memset(&copy, 0, sizeof(copy));
    copy.dbfs = -90.0f;

    if (xSemaphoreTake(_data_mutex, pdMS_TO_TICKS(10)) == pdTRUE) {
        copy = _latest_data;
        xSemaphoreGive(_data_mutex);
    }
    return copy;
}
