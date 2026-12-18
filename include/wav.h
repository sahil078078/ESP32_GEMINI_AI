#pragma once
#include <stdint.h>
#include <stddef.h>

void wavHeader(uint8_t out[44], uint32_t rate, uint32_t bytes);
struct PcmSink {
    virtual bool samples(const int16_t *pcm, size_t count, uint32_t rate) = 0;
    virtual ~PcmSink() = default;
};
// RIFF parser accepts extra chunks and odd-byte padding. PCM is validated before playback.
class WavPlayer {
public:
    explicit WavPlayer(PcmSink &sink) : sink(sink) {}
    bool push(uint8_t b);
    bool finish();
private:
    enum Stage { Riff, Chunk, Format, Skip, Data, Pad } stage = Riff;
    PcmSink &sink;
    uint8_t header[16]{}, low = 0;
    unsigned used = 0;
    uint32_t left = 0, riffLeft = 0, rate = 0;
    bool odd = false, half = false, haveData = false;
    int16_t pcm[192];
    size_t count = 0;
    bool flush();
};
