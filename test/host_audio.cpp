// Standalone native C++ checks. Build command is in docs/TESTING.md.
#include "gemini_client.h"
#include "base64_stream.h"
#include <cassert>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

struct Reader : ByteReader {
    explicit Reader(const std::string &s) : s(s) {}
    int next() override { return i<s.size() ? uint8_t(s[i++]) : -1; }
    std::string s;
    size_t i=0;
};
struct Sink : PcmSink {
    std::vector<int16_t> pcm;
    uint32_t rate=0;
    bool samples(const int16_t *p,size_t n,uint32_t hz) override {
        assert(n<=192);
        pcm.insert(pcm.end(),p,p+n);
        rate=hz;
        return true;
    }
};
std::string encode(const std::vector<uint8_t> &v) {
    std::string s(4*((v.size()+2)/3),'\0');
    assert(encode64(v.data(),v.size(),&s[0])==s.size());
    return s;
}
bool decode(const std::string &s,std::vector<uint8_t> &v) {
    Decoder64 d;
    for (char c:s) {
        uint8_t out[3]; size_t n;
        if (!d.push(c,out,n)) return false;
        v.insert(v.end(),out,out+n);
    }
    return d.complete();
}
void base64Tests() {
    const char *vectors[]={"","Zg==","Zm8=","Zm9v","Zm9vYg==","Zm9vYmE=","Zm9vYmFy"};
    std::string value="foobar";
    for (int n=0;n<=6;++n) {
        std::vector<uint8_t> v(value.begin(),value.begin()+n);
        assert(encode(v)==vectors[n]);
        std::vector<uint8_t> out;
        if (n) assert(decode(vectors[n],out) && v==out);
    }
    for (int n=1;n<800;++n) {
        std::vector<uint8_t> v(n), out;
        for (int i=0;i<n;++i) v[i]=uint8_t(i*91+n);
        assert(decode(encode(v),out) && out==v);
    }
    for (const char *bad : {"", "Zg=", "=m9v", "Z===", "Zg=0", "Zh==", "Zm9=", "Zg==AA==", "Zm!v"}) {
        std::vector<uint8_t> out;
        assert(!decode(bad,out));
    }
}
void wavTests() {
    std::vector<uint8_t> v(48);
    wavHeader(v.data(),16000,4);
    const uint8_t reference[]={82,73,70,70,40,0,0,0,87,65,86,69,102,109,116,32,16,0,0,0,
        1,0,1,0,128,62,0,0,0,125,0,0,2,0,16,0,100,97,116,97,4,0,0,0};
    assert(!memcmp(v.data(),reference,44));
    v[45]=128; v[46]=255; v[47]=127;
    v.insert(v.begin()+36,{'J','U','N','K',1,0,0,0,7,0}); v[4]+=10;
    auto play=[](const std::vector<uint8_t> &bytes,Sink &sink) {
        WavPlayer player(sink);
        for (uint8_t b:bytes) if (!player.push(b)) return false;
        return player.finish();
    };
    Sink sink;
    assert(play(v,sink) && sink.rate==16000 && sink.pcm==std::vector<int16_t>({-32768,32767}));
    v.pop_back();
    assert(!play(v,sink));
    v[22]=2;
    assert(!play(v,sink));
}
void responseTests() {
    Reply reply;
    Sink sink;
    assert(mockAnswer(reply) && !strcmp(reply.text,"JARVIS mock reply."));
    assert(mockSpeech(sink) && sink.rate==24000 && sink.pcm.size()==6000);
    std::string prefix=R"({"candidates":[{"content":{"parts":[)";
    std::string suffix=R"(]},"finishReason":"STOP"}]})";
    Reader text(prefix+R"({"text":"ignore","thought":true},{"text":"\u0928\u0aae \ud83d\ude03"})"+suffix);
    assert(!readGeminiResponse(text,reply,nullptr));
    assert(!strcmp(reply.text,"\xe0\xa4\xa8\xe0\xaa\xae \xf0\x9f\x98\x83"));
    for (auto body: {std::string("{}"),prefix+"{}"+suffix,
        prefix+R"({"text":"\ud800"})"+suffix, prefix+R"({"text":"cut"})",
        prefix+"{\"text\":\""+std::string(ANSWER_BYTES,'x')+"\"}"+suffix}) {
        Reader bad(body);
        assert(readGeminiResponse(bad,reply,nullptr));
    }
    for (auto part: {R"({"inlineData":{"mimeType":"audio/mpeg","data":"AAAA"}})",
                     R"({"inlineData":{"mimeType":"audio/wav","data":"!!"}})",
                     R"({"inlineData":{"mimeType":"audio/wav","data":"AAAA"}})"}) {
        Reader bad(prefix+part+suffix);
        assert(readGeminiResponse(bad,reply,&sink));
    }
}
int main() {
    base64Tests();
    wavTests();
    responseTests();
    std::cout<<"PASS: Base64 vectors and boundaries, WAV/PCM, JSON/Unicode, mock answer and streamed mock audio.\n";
}
