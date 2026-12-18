#include <Arduino.h>
#include <esp_heap_caps.h>
#include "config.h"
#include "app_state.h"

void logMemory(const char *stage) {
    if (!DEBUG_MODE) return;
    const uint32_t caps = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
    Serial.printf("[%s] heap=%u largest=%u min=%u bytes\n", stage,
                  heap_caps_get_free_size(caps), heap_caps_get_largest_free_block(caps),
                  heap_caps_get_minimum_free_size(caps));
}

static State current = State::BOOTING;
State currentState() { return current; }
void setState(State state) {
    current = state;
    static const char *const names[] = {"BOOTING","WIFI_CONNECTING","IDLE","RECORDING",
        "GEMINI_PROCESSING","TTS_PROCESSING","PLAYING","ERROR","RECONNECTING"};
    Serial.printf("[%lu ms] %s\n", millis(), names[static_cast<unsigned>(state)]);
    if (LED_PIN >= 0) digitalWrite(LED_PIN, state == State::RECORDING);
}
