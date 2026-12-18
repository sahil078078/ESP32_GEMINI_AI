#include <Arduino.h>
#include <esp_http_client.h>
#include <esp_crt_bundle.h>
#include <time.h>
#include "gemini_client.h"
#include "app_state.h"
#include "base64_stream.h"
#include "config.h"
#include "credentials.h"

namespace {
// The pinned Arduino SDK omits MBEDTLS_HAVE_TIME_DATE. Keep its CA/hostname
// verification and check the UTC validity interval of each real peer certificate.
using Verify = int (*)(void *, mbedtls_x509_crt *, int, uint32_t *);
static Verify bundleVerify;
static void *bundleContext;
int verifyDates(void *, mbedtls_x509_crt *cert, int depth, uint32_t *flags) {
    int result = bundleVerify(bundleContext,cert,depth,flags);
    if (result || (!cert->raw.p && depth>0)) return result;
    time_t now=time(nullptr);
    struct tm t{};
    if (!gmtime_r(&now,&t)) return MBEDTLS_ERR_X509_FATAL_ERROR;
    mbedtls_x509_time utc{t.tm_year+1900,t.tm_mon+1,t.tm_mday,t.tm_hour,t.tm_min,t.tm_sec};
    if (mbedtls_x509_time_cmp(&utc,&cert->valid_from)<0) *flags |= MBEDTLS_X509_BADCERT_FUTURE;
    if (mbedtls_x509_time_cmp(&utc,&cert->valid_to)>0) *flags |= MBEDTLS_X509_BADCERT_EXPIRED;
    return 0;
}
esp_err_t attachTrust(void *context) {
    auto *conf=static_cast<mbedtls_ssl_config *>(context);
    esp_err_t err=esp_crt_bundle_attach(conf);
    if (err!=ESP_OK) return err;
    bundleVerify=conf->MBEDTLS_PRIVATE(f_vrfy);
    bundleContext=conf->MBEDTLS_PRIVATE(p_vrfy);
    if (!bundleVerify) return ESP_FAIL;
    mbedtls_ssl_conf_verify(conf,verifyDates,nullptr);
    return ESP_OK;
}
struct Session {
    esp_http_client_handle_t http = nullptr;
    uint32_t start = millis();
    bool inTime() const { return millis()-start < REQUEST_TIMEOUT_MS; }
    ~Session() {
        if (http) esp_http_client_cleanup(http);
        Serial.printf("Request time %lu ms\n", millis()-start);
        logMemory("after HTTPS");
    }
};

// The first pass only measures the JSON body. The second streams the same bytes.
class Writer {
public:
    explicit Writer(Session *session) : session(session) {}
    size_t length=0;
    bool raw(const char *p, size_t n) {
        length+=n;
        if (!session) return true;
        while (n) {
            size_t part=std::min(n,sizeof(buffer)-used);
            memcpy(buffer+used,p,part);
            p+=part; n-=part; used+=part;
            if (used==sizeof(buffer) && !flush()) return false;
        }
        return true;
    }
    bool raw(const char *s) { return raw(s,strlen(s)); }
    bool quoted(const char *s) {
        if (!raw("\"")) return false;
        for (; *s; ++s) {
            unsigned char c=*s;
            if (c<32) {
                char esc[7];
                snprintf(esc,sizeof(esc),"\\u%04x",c);
                if (!raw(esc)) return false;
            } else {
                if ((c=='"' || c=='\\') && !raw("\\")) return false;
                if (!raw(s,1)) return false;
            }
        }
        return raw("\"");
    }
    bool audio(Recording &r) {
        if (!session) { length+=4*((r.bytes()+2)/3); return true; }
        char encoded[512];
        for (size_t i=0; i<r.bytes(); i+=384) {
            size_t n=std::min(size_t(384),r.bytes()-i);
            if (!raw(encoded,encode64(r.wav+i,n,encoded))) return false;
        }
        r.release();
        return true;
    }
    bool flush() {
        size_t pos=0;
        while (pos<used) {
            if (!session->inTime()) return false;
            int n=esp_http_client_write(session->http,buffer+pos,used-pos);
            if (n<=0) return false;
            pos+=n;
            delay(1);
        }
        used=0;
        return true;
    }
private:
    Session *session;
    char buffer[1024];
    size_t used=0;
};
bool requestBody(Writer &w, Recording *r, const char *speech) {
    if (speech) {
        return w.raw(R"({"contents":[{"parts":[{"text":)") && w.quoted(speech) &&
            w.raw(R"(}]}],"generationConfig":{"responseModalities":["AUDIO"],"speechConfig":{"voiceConfig":{"prebuiltVoiceConfig":{"voiceName":)") &&
            w.quoted(TTS_VOICE) && w.raw("}}}}}");
    }
    if (!w.raw(R"({"systemInstruction":{"parts":[{"text":)") || !w.quoted(SYSTEM_INSTRUCTION) ||
        !w.raw(R"(}]},"generationConfig":{"maxOutputTokens":192,"thinkingConfig":{"thinkingLevel":"MINIMAL"}},"contents":[{"parts":[{"text":)") ||
        !w.quoted(r ? "Answer the spoken question in one or two short sentences." :
                       "Introduce yourself in one short sentence.") || !w.raw("}")) return false;
    if (r && !(w.raw(R"(,{"inlineData":{"mimeType":"audio/wav","data":")") && w.audio(*r) && w.raw("\"}}"))) return false;
    return w.raw("]}]}");
}
class HttpReader : public ByteReader {
public:
    explicit HttpReader(Session &s) : session(s) {}
    int next() override {
        if (pos<count) return bytes[pos++];
        if (!session.inTime()) return -2;
        int n=esp_http_client_read(session.http,reinterpret_cast<char *>(bytes),sizeof(bytes));
        if (n==0 && esp_http_client_is_complete_data_received(session.http)) return -1;
        if (n<=0) return -2;
        pos=1; count=n;
        delay(1);
        return bytes[0];
    }
private:
    Session &session;
    uint8_t bytes[1024];
    size_t pos=0, count=0;
};
const char *statusHelp(int code) {
    switch (code) {
    case 400: return "Invalid request, key, model settings or audio.";
    case 401: case 403: return "Check API key, permissions and region.";
    case 404: return "Model or endpoint unavailable.";
    case 429: return "Quota/rate limit reached. Check AI Studio before trying again.";
    case 500: case 503: return "Gemini temporarily unavailable. Try later.";
    default: return "Unexpected HTTP response.";
    }
}
bool request(Recording *r, const char *speech, Reply &reply, PcmSink *sink) {
    if (!geminiKey[0] || !strcmp(geminiKey,"YOUR_GEMINI_API_KEY")) {
        Serial.println("Set GEMINI_API_KEY in include/secrets.h.");
        return false;
    }
    Session session;
    char url[196];
    const char *model=speech ? GEMINI_TTS_MODEL : GEMINI_MODEL;
    if (snprintf(url,sizeof(url),"https://generativelanguage.googleapis.com/v1beta/models/%s:generateContent",model)
        >= int(sizeof(url))) return false;
    esp_http_client_config_t cfg{};
    cfg.url=url;
    cfg.method=HTTP_METHOD_POST;
    cfg.timeout_ms=HTTPS_IO_TIMEOUT_MS;
    cfg.crt_bundle_attach=attachTrust;
    cfg.disable_auto_redirect=true;
    cfg.buffer_size=2048;
    cfg.buffer_size_tx=1024;
    session.http=esp_http_client_init(&cfg);
    if (!session.http) { Serial.println("Insufficient memory for HTTPS client."); return false; }
    if (esp_http_client_set_header(session.http,"Content-Type","application/json")!=ESP_OK ||
        esp_http_client_set_header(session.http,"x-goog-api-key",geminiKey)!=ESP_OK ||
        esp_http_client_set_header(session.http,"Accept-Encoding","identity")!=ESP_OK) {
        Serial.println("Unable to allocate HTTPS headers."); return false;
    }
    size_t length;
    {
        Writer counter(nullptr);
        if (!requestBody(counter,r,speech)) return false;
        length=counter.length;
    }
    Serial.printf("POST %s (%u bytes)\n",model,unsigned(length));
    logMemory("before TLS");
    esp_err_t err=esp_http_client_open(session.http,length);
    if (err!=ESP_OK) {
        Serial.printf("HTTPS open failed (%s). Check Internet, clock, trust bundle and heap.\n",esp_err_to_name(err));
        return false;
    }
    logMemory("TLS connected");
    {
        Writer writer(&session);
        if (!requestBody(writer,r,speech) || writer.length!=length || !writer.flush()) {
            Serial.println("HTTPS request write failed or timed out."); return false;
        }
    }
    if (esp_http_client_fetch_headers(session.http)<0) {
        Serial.println("No complete HTTP headers. Check Internet or timeout."); return false;
    }
    int code=esp_http_client_get_status_code(session.http);
    Serial.printf("Gemini HTTP %d\n",code);
    if (code!=200) { Serial.println(statusHelp(code)); return false; }
    HttpReader reader(session);
    const char *failure=readGeminiResponse(reader,reply,sink);
    if (failure) Serial.println(failure);
    return !failure;
}
}
bool askGemini(Recording *recording, Reply &reply) {
    bool ok=request(recording,nullptr,reply,nullptr);
    if (recording) recording->release();
    return ok;
}
bool speakGemini(const char *text, PcmSink &speaker) {
    static Reply unused;
    return request(nullptr,text,unused,&speaker);
}
