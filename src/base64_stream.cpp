#include "base64_stream.h"
static const char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

size_t encode64(const uint8_t *src, size_t n, char *out) {
    size_t written = 0;
    for (size_t i = 0; i < n; i += 3) {
        uint32_t bits = uint32_t(src[i]) << 16;
        if (i+1 < n) bits |= uint32_t(src[i+1]) << 8;
        if (i+2 < n) bits |= src[i+2];
        out[written++] = alphabet[bits >> 18];
        out[written++] = alphabet[(bits >> 12) & 63];
        out[written++] = i+1 < n ? alphabet[(bits >> 6) & 63] : '=';
        out[written++] = i+2 < n ? alphabet[bits & 63] : '=';
    }
    return written;
}

bool Decoder64::push(char c, uint8_t out[3], size_t &count) {
    count = 0;
    if (ended) return false;
    unsigned v;
    if (c >= 'A' && c <= 'Z') v = c-'A';
    else if (c >= 'a' && c <= 'z') v = c-'a'+26;
    else if (c >= '0' && c <= '9') v = c-'0'+52;
    else if (c == '+') v = 62;
    else if (c == '/') v = 63;
    else if (c == '=') v = 64;
    else return false;
    quad[used++] = v;
    if (used < 4) return true;
    used = 0;
    if (quad[0] >= 64 || quad[1] >= 64) return false;
    ended = quad[3] == 64;
    if (quad[2] == 64 && (!ended || (quad[1] & 15))) return false;
    if (ended && quad[2] != 64 && (quad[2] & 3)) return false;
    out[count++] = (quad[0] << 2) | (quad[1] >> 4);
    if (quad[2] != 64) out[count++] = (quad[1] << 4) | (quad[2] >> 2);
    if (!ended) out[count++] = (quad[2] << 6) | quad[3];
    seen = true;
    return true;
}
