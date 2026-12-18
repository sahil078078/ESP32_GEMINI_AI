#include "gemini_response.h"
#include "base64_stream.h"
#include <ctype.h>
#include <string.h>
#include <stdlib.h>

namespace {
enum Field { Ignore, Root, Candidates, Candidate, Content, Parts, Part, Inline,
             Text, Data, Mime, Thought, Finish };
Field child(Field parent, const char *key) {
    if (parent==Root && !strcmp(key,"candidates")) return Candidates;
    if (parent==Candidate && !strcmp(key,"content")) return Content;
    if (parent==Candidate && !strcmp(key,"finishReason")) return Finish;
    if (parent==Content && !strcmp(key,"parts")) return Parts;
    if (parent==Part && !strcmp(key,"text")) return Text;
    if (parent==Part && !strcmp(key,"thought")) return Thought;
    if (parent==Part && !strcmp(key,"inlineData")) return Inline;
    if (parent==Inline && !strcmp(key,"data")) return Data;
    if (parent==Inline && !strcmp(key,"mimeType")) return Mime;
    return Ignore;
}
struct Discard : PcmSink {
    bool samples(const int16_t *, size_t, uint32_t) override { return false; }
};

class Parser {
public:
    Parser(ByteReader &src, Reply &reply, PcmSink *speaker)
        : src(src), out(reply), audio(speaker != nullptr), wav(speaker ? *speaker : discard) {}
    const char *run() {
        out.text[0] = 0;
        advance();
        space();
        if (c!='{' || !value(Root,0)) return err;
        space();
        if (c!=-1) return "Incomplete network response or trailing JSON data.";
        if (!stopped) return "Gemini did not return a completed candidate.";
        if (audio && !received) return "Empty Gemini TTS response.";
        if (!audio && (!length || !out.text[strspn(out.text," \r\n\t")])) return "Empty Gemini text response.";
        return nullptr;
    }
private:
    ByteReader &src;
    Reply &out;
    bool audio;
    Discard discard;
    WavPlayer wav;
    Decoder64 decoder;
    int c = 0;
    size_t length = 0;
    bool thought = false, received = false, hasMime = false, stopped = false;
    const char *err = "Malformed or incomplete Gemini JSON.";
    bool fail(const char *reason) { err=reason; return false; }
    void advance() { c=src.next(); }
    void space() { while (c==' ' || c=='\r' || c=='\n' || c=='\t') advance(); }
    bool take(int expected) {
        if (c!=expected) return false;
        advance();
        return true;
    }
    bool hex4(unsigned &u) {
        u=0;
        for (int i=0; i<4; ++i) {
            if (c<0 || !isxdigit(c)) return false;
            u=(u<<4) | (isdigit(c) ? c-'0' : tolower(c)-'a'+10);
            advance();
        }
        return true;
    }
    template<class Emit> bool string(Emit emit) {
        if (!take('"')) return false;
        while (c!='"') {
            if (c<32) return false;
            if (c!='\\') {
                if (!emit(c)) return false;
                advance();
                continue;
            }
            advance();
            if (c=='u') {
                advance();
                unsigned u;
                if (!hex4(u) || (u>=0xdc00 && u<=0xdfff)) return false;
                if (u>=0xd800 && u<=0xdbff) {
                    unsigned low;
                    if (!take('\\') || !take('u') || !hex4(low) || low<0xdc00 || low>0xdfff) return false;
                    u=0x10000+((u-0xd800)<<10)+(low-0xdc00);
                }
                if (u<128) { if (!emit(u)) return false; }
                else {
                    int shift = u<0x800 ? 6 : u<0x10000 ? 12 : 18;
                    int prefix = shift==6 ? 0xc0 : shift==12 ? 0xe0 : 0xf0;
                    if (!emit(prefix | (u>>shift))) return false;
                    for (shift-=6; shift>=0; shift-=6)
                        if (!emit(0x80 | ((u>>shift)&63))) return false;
                }
            } else {
                const char *keys="\"\\/bfnrt", *values="\"\\/\b\f\n\r\t";
                const char *p = c>0 ? strchr(keys,c) : nullptr;
                if (!p || !emit(values[p-keys])) return false;
                advance();
            }
        }
        return take('"');
    }
    bool shortString(char *buf, size_t cap) {
        size_t n=0;
        bool fits=true;
        if (!string([&](int b) {
            if (!b || n+1>=cap) fits=false;
            else buf[n++]=b;
            return true;
        })) return false;
        buf[fits ? n : 0]=0;
        return true;
    }
    bool scalar(Field field) {
        if (c!='"') {
            char atom[48]; size_t n=0;
            while (c>=0 && c!=',' && c!='}' && c!=']' && !isspace(c)) {
                if (n+1>=sizeof(atom)) return false;
                atom[n++]=c; advance();
            }
            atom[n]=0;
            if (field==Thought) thought=!strcmp(atom,"true");
            if (!strcmp(atom,"true") || !strcmp(atom,"false") || !strcmp(atom,"null")) return true;
            char *end=nullptr;
            strtod(atom,&end);
            return n && (isdigit(atom[0]) || atom[0]=='-') && end==atom+n;
        }
        if (!audio && field==Text)
            return string([&](int b) {
                if (!b || length+1 >= sizeof(out.text)) return fail("Gemini text exceeds reply buffer.");
                out.text[length++]=b; out.text[length]=0;
                return true;
            });
        if (field==Finish || (audio && field==Mime)) {
            char token[96];
            if (!shortString(token,sizeof(token))) return false;
            if (field==Finish) {
                stopped=!strcmp(token,"STOP");
                return stopped || fail("Gemini candidate blocked, truncated or otherwise unfinished.");
            }
            hasMime=!strcmp(token,"audio/wav") || !strcmp(token,"audio/wave") || !strcmp(token,"audio/x-wav");
            return hasMime || fail("Unsupported TTS MIME type. Expected PCM in WAV.");
        }
        if (audio && field==Data) {
            if (received) return fail("Unexpected second audio payload.");
            if (!string([&](int b) {
                uint8_t bytes[3]; size_t n;
                if (!decoder.push(b,bytes,n)) return fail("Invalid Base64 audio.");
                for (size_t i=0;i<n;++i)
                    if (!wav.push(bytes[i])) return fail("Invalid WAV/PCM or speaker write failure.");
                return true;
            })) return false;
            received=decoder.complete() && wav.finish();
            return received || fail("Incomplete Base64, WAV or speaker output.");
        }
        return string([](int) { return true; });
    }
    bool value(Field field, unsigned depth) {
        if (depth>14) return false;
        space();
        if (c!='{' && c!='[') return scalar(field);
        bool object = c=='{';
        int close = object ? '}' : ']';
        size_t mark = length;
        if (field==Part) thought=false;
        if (field==Inline) hasMime=false;
        advance(); space();
        if (take(close)) return true;
        unsigned index=0;
        for (;;) {
            Field sub=Ignore;
            if (object) {
                char key[32];
                if (!shortString(key,sizeof(key))) return false;
                sub=child(field,key);
                space();
                if (!take(':')) return false;
            } else if (field==Candidates && index==0) sub=Candidate;
            else if (field==Parts) sub=Part;
            if (!value(sub,depth+1)) return false;
            ++index;
            space();
            if (take(close)) break;
            if (!take(',')) return false;
            space();
        }
        if (field==Part && thought) { length=mark; out.text[length]=0; }
        if (audio && field==Inline && !hasMime) return fail("Missing audio MIME type.");
        return true;
    }
};
}
const char *readGeminiResponse(ByteReader &src, Reply &out, PcmSink *speaker) {
    Parser parser(src,out,speaker);
    return parser.run();
}
