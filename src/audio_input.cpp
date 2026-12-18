#include <Arduino.h>
#include <esp_heap_caps.h>
#include "audio_input.h"
#include "config.h"
#include "i2s_port.h"

static i2s_chan_handle_t rx;
static bool running;

void Recording::release() {
    free(wav);
    wav = nullptr;
    capacity = frames = 0;
}
bool Recording::allocate() {
    release();
    const uint32_t caps = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
    const size_t desired = MAX_RECORDING_SECONDS * MICROPHONE_SAMPLE_RATE;
    const size_t step = MICROPHONE_SAMPLE_RATE / 4;
    size_t available = heap_caps_get_free_size(caps);
    for (size_t n = desired; n >= step; n -= step) {
        if (available < n*2 + 44 + TLS_HEAP_RESERVE) continue;
        wav = static_cast<uint8_t *>(heap_caps_malloc(n*2+44, caps));
        if (wav && heap_caps_get_largest_free_block(caps) >= TLS_BLOCK_RESERVE) {
            capacity = n;
            if (n < desired) Serial.printf("RAM limit: recording reduced to %u ms to leave space for TLS.\n",
                                          unsigned(1000*n/MICROPHONE_SAMPLE_RATE));
            return true;
        }
        release();
    }
    Serial.println("Insufficient internal RAM for even 250 ms of recording plus TLS.");
    return false;
}

bool Mic::begin() { return initI2s(rx, true); }
bool Mic::start() {
    running = rx && i2s_channel_enable(rx) == ESP_OK;
    return running;
}
void Mic::stop() {
    if (running) i2s_channel_disable(rx);
    running = false;
}
bool Mic::read(int16_t *out, size_t limit, size_t &frames) {
    int32_t slots[128*2];
    size_t bytes = 0;
    limit = std::min(limit, size_t(128));
    if (!running || !limit || i2s_channel_read(rx, slots, limit*8, &bytes, 150) != ESP_OK ||
        !bytes || bytes % 8) return false;
    frames = bytes/8;
    for (size_t i=0; i<frames; ++i) {
        // L/R grounded selects left. INMP441 puts signed 24-bit data in bits 31..8.
        int32_t signed24 = slots[2*i] >> 8;
        float value = signed24 * (MICROPHONE_GAIN / 256.0f);
        out[i] = static_cast<int16_t>(std::max(-32768.0f, std::min(32767.0f, value)));
    }
    return true;
}
