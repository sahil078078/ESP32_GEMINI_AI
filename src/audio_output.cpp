#include <Arduino.h>
#include "audio_output.h"
#include "config.h"
#include "app_state.h"
#include "i2s_port.h"

static i2s_chan_handle_t tx;
bool Speaker::begin() {
    if (!initI2s(tx, false)) return false;
    clockRate = SPEAKER_SAMPLE_RATE;
    return true;
}
bool Speaker::samples(const int16_t *pcm, size_t count, uint32_t rate) {
    if (!tx) return false;
    if (!playing) {
        if (rate != clockRate) {
            i2s_std_clk_config_t clock = I2S_STD_CLK_DEFAULT_CONFIG(rate);
            if (i2s_channel_reconfig_std_clock(tx, &clock) != ESP_OK) return false;
            clockRate = rate;
        }
        if (i2s_channel_enable(tx) != ESP_OK) return false;
        playing = true;
        setState(State::PLAYING);
        Serial.printf("Speaker: %u Hz mono PCM\n", unsigned(rate));
    }
    int16_t stereo[128*2];
    while (count) {
        size_t n = std::min(count, size_t(128));
        for (size_t i=0; i<n; ++i) {
            // Volume is statically constrained to [0,1]. Feed either MAX98357A channel.
            stereo[2*i] = stereo[2*i+1] = static_cast<int16_t>(pcm[i]*SPEAKER_VOLUME);
        }
        const uint8_t *p = reinterpret_cast<const uint8_t *>(stereo);
        size_t remain = n*4;
        while (remain) {
            size_t done = 0;
            if (i2s_channel_write(tx,p,remain,&done,200) != ESP_OK || !done) return false;
            p += done;
            remain -= done;
        }
        count -= n;
        pcm += n;
    }
    return true;
}
void Speaker::stop(bool drain) {
    if (!playing) return;
    if (drain) delay(2 + (5*128*1000)/clockRate);
    i2s_channel_disable(tx);
    playing = false;
    Serial.println(drain ? "Playback complete." : "Playback interrupted.");
}
bool Speaker::tone() {
    int16_t pcm[120];
    const unsigned total = SPEAKER_SAMPLE_RATE/2;
    for (unsigned i=0; i<total;) {
        size_t n = std::min(size_t(total-i), sizeof(pcm)/sizeof(*pcm));
        for (size_t j=0; j<n; ++j, ++i)
            pcm[j] = int16_t(9000 * sin(2.0 * PI * 440 * i / SPEAKER_SAMPLE_RATE));
        if (!samples(pcm,n,SPEAKER_SAMPLE_RATE)) { stop(false); return false; }
    }
    stop(true);
    return true;
}
