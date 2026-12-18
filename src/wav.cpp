#include "wav.h"
#include <string.h>
static uint32_t le32(const uint8_t *p) {
    return p[0] | (uint32_t(p[1])<<8) | (uint32_t(p[2])<<16) | (uint32_t(p[3])<<24);
}
static void put32(uint8_t *p, uint32_t v) {
    for (int i=0; i<4; ++i) p[i] = v >> (8*i);
}
void wavHeader(uint8_t out[44], uint32_t rate, uint32_t bytes) {
    memcpy(out, "RIFF....WAVEfmt ", 16);
    put32(out+4, 36+bytes);
    put32(out+16, 16);
    put32(out+20, 0x00010001); // PCM, one channel
    put32(out+24, rate);
    put32(out+28, rate*2);
    put32(out+32, 0x00100002); // 2-byte alignment, 16 bits
    memcpy(out+36, "data", 4);
    put32(out+40, bytes);
}
bool WavPlayer::flush() {
    if (count && !sink.samples(pcm, count, rate)) return false;
    count = 0;
    return true;
}
bool WavPlayer::push(uint8_t b) {
    if (stage != Riff) {
        if (!riffLeft) return false;
        --riffLeft;
    }
    switch (stage) {
    case Riff:
        header[used++] = b;
        if (used < 12) return true;
        if (memcmp(header,"RIFF",4) || memcmp(header+8,"WAVE",4) || le32(header+4)<36) return false;
        riffLeft = le32(header+4)-4;
        stage = Chunk;
        used = 0;
        return true;
    case Chunk:
        header[used++] = b;
        if (used < 8) return true;
        left = le32(header+4);
        if (left > riffLeft) return false;
        odd = left & 1;
        used = 0;
        if (!memcmp(header,"fmt ",4)) {
            if (rate || left < 16) return false;
            stage = Format;
        } else if (!memcmp(header,"data",4)) {
            if (!rate || odd || !left || haveData) return false;
            stage = Data;
            haveData = true;
        } else stage = left ? Skip : Chunk;
        return true;
    case Format:
        header[used++] = b;
        if (used == 16) {
            rate = le32(header+4);
            if (le32(header)!=0x00010001 || rate<8000 || rate>48000 ||
                le32(header+8)!=rate*2 || le32(header+12)!=0x00100002) return false;
            used = 0;
            stage = Skip;
        }
        break;
    case Data:
        if (half) {
            pcm[count++] = static_cast<int16_t>(low | (uint16_t(b)<<8));
            if (count == sizeof(pcm)/sizeof(*pcm) && !flush()) return false;
        } else low = b;
        half = !half;
        break;
    case Skip: break;
    case Pad: stage = Chunk; return true;
    }
    if (--left == 0) stage = odd ? Pad : Chunk;
    return true;
}
bool WavPlayer::finish() {
    return haveData && !half && !riffLeft && stage == Chunk && !used && flush();
}
