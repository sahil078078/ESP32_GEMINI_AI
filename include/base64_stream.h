#pragma once
#include <stdint.h>
#include <stddef.h>

// Non-final slices must have a multiple of three bytes. Output needs 4*ceil(n/3).
size_t encode64(const uint8_t *src, size_t n, char *out);
class Decoder64 {
public:
    bool push(char c, uint8_t out[3], size_t &count);
    bool complete() const { return used == 0 && seen; }
private:
    uint8_t quad[4]{};
    unsigned used = 0;
    bool ended = false, seen = false;
};
