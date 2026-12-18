#include "gemini_client.h"
#include "base64_stream.h"
#include <string.h>

namespace {
class TextReader : public ByteReader {
public:
    explicit TextReader(const char *s) : p(s) {}
    int next() override { return *p ? uint8_t(*p++) : -1; }
private:
    const char *p;
};
// Produce a synthetic API response on demand, including a quarter-second PCM chime.
class ToneReader : public ByteReader {
public:
    ToneReader() { wavHeader(header,rate,frames*2); }
    int next() override {
        if (*prefix) return *prefix++;
        if (offset==encodedSize && binaryPos<44+frames*2) {
            uint8_t slice[3]; size_t n=0;
            while (n<3 && binaryPos<44+frames*2) {
                if (binaryPos<44) slice[n++]=header[binaryPos];
                else {
                    unsigned byte=binaryPos-44;
                    int16_t sample=(byte/2/24)%2 ? 3500 : -3500;
                    slice[n++]=uint16_t(sample) >> (8*(byte%2));
                }
                ++binaryPos;
            }
            encodedSize=encode64(slice,n,encoded);
            offset=0;
        }
        if (offset<encodedSize) return encoded[offset++];
        return *suffix ? *suffix++ : -1;
    }
private:
    static constexpr unsigned rate=24000, frames=rate/4;
    const char *prefix=R"({"candidates":[{"content":{"parts":[{"inlineData":{"data":")";
    const char *suffix=R"(","mimeType":"audio/wav"}}]},"finishReason":"STOP"}]})";
    uint8_t header[44];
    char encoded[4];
    unsigned binaryPos=0;
    size_t offset=0, encodedSize=0;
};
}
bool mockAnswer(Reply &reply) {
    TextReader src(R"({"candidates":[{"content":{"parts":[{"text":"JARVIS mock reply."}]},"finishReason":"STOP"}]})");
    return !readGeminiResponse(src,reply,nullptr);
}
bool mockSpeech(PcmSink &speaker) {
    ToneReader src;
    Reply ignored;
    return !readGeminiResponse(src,ignored,&speaker);
}
