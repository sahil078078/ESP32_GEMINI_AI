#pragma once
#include <stddef.h>
#include <stdint.h>

struct Recording {
    uint8_t *wav = nullptr;
    size_t frames = 0, capacity = 0;
    size_t bytes() const { return 44 + frames*2; }
    bool allocate();
    void release();
    ~Recording() { release(); }
    Recording() = default;
    Recording(const Recording &) = delete;
    Recording &operator=(const Recording &) = delete;
};
namespace Mic {
    bool begin();
    bool start();
    void stop();
    bool read(int16_t *out, size_t limit, size_t &frames);
}
