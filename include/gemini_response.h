#pragma once
#include "wav.h"

struct ByteReader {
    virtual int next() = 0; // byte, -1 for clean end, -2 for transport failure
    virtual ~ByteReader() = default;
};
constexpr size_t ANSWER_BYTES = 1536;
struct Reply {
    char text[ANSWER_BYTES]{};
};
// A null speaker selects text output. Returns a credential-free diagnostic on failure.
const char *readGeminiResponse(ByteReader &source, Reply &reply, PcmSink *speaker);
