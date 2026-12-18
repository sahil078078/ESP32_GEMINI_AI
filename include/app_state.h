#pragma once
enum class State { BOOTING, WIFI_CONNECTING, IDLE, RECORDING, GEMINI_PROCESSING,
                   TTS_PROCESSING, PLAYING, ERROR, RECONNECTING };
void setState(State state);
State currentState();
void logMemory(const char *stage);
