#pragma once
#include "wav.h"
class Speaker : public PcmSink {
public:
    bool begin();
    bool samples(const int16_t *pcm, size_t count, uint32_t rate) override;
    void stop(bool drain);
    bool tone();
private:
    uint32_t clockRate = 0;
    bool playing = false;
};
