#pragma once
#include <stdint.h>

// Select a diagnostic here, or define JARVIS_MODE in the environment build flags.
enum class Mode { Assistant, Boot, Wifi, Mic, Speaker, Button, Text, Audio, Tts, Mock };
#ifndef JARVIS_MODE
#define JARVIS_MODE Mode::Assistant
#endif
constexpr Mode RUN_MODE = JARVIS_MODE;
constexpr int MIC_BCLK = 26, MIC_WS = 25, MIC_DATA = 33;
constexpr int AMP_BCLK = 27, AMP_WS = 14, AMP_DATA = 22;
constexpr int BUTTON_PIN = 32, LED_PIN = 2; // Set LED_PIN to -1 to disable.
constexpr char GEMINI_MODEL[] = "gemini-3.1-flash-lite";
constexpr char GEMINI_TTS_MODEL[] = "gemini-3.8-flash-lite-tts";
constexpr char TTS_VOICE[] = "Kore";
#define JARVIS_NAME "JARVIS"
constexpr char ASSISTANT_NAME[] = JARVIS_NAME;
constexpr char SYSTEM_INSTRUCTION[] =
    "You are " JARVIS_NAME ", a friendly, intelligent and helpful personal AI voice assistant. "
    "Understand questions in Hindi, English and Gujarati. Respond in the same language as the user whenever possible. "
    "Keep answers short, natural, accurate and suitable for spoken conversation. Avoid unnecessary explanations, "
    "markdown and special symbols. If you do not know something, say so clearly.";
constexpr unsigned MAX_RECORDING_SECONDS = 3;
constexpr uint32_t MICROPHONE_SAMPLE_RATE = 16000, SPEAKER_SAMPLE_RATE = 24000;
constexpr float MICROPHONE_GAIN = 2.0f, SPEAKER_VOLUME = 0.12f;
constexpr uint32_t WIFI_TIMEOUT_MS = 12000, TIME_SYNC_TIMEOUT_MS = 15000;
constexpr uint32_t HTTPS_IO_TIMEOUT_MS = 30000, REQUEST_TIMEOUT_MS = 90000;
constexpr uint32_t DEBOUNCE_MS = 30;
constexpr unsigned TLS_HEAP_RESERVE = 80 * 1024, TLS_BLOCK_RESERVE = 36 * 1024;
constexpr bool DEBUG_MODE = true;
static_assert(MAX_RECORDING_SECONDS > 0 && MAX_RECORDING_SECONDS <= 30);
static_assert(MICROPHONE_GAIN > 0 && MICROPHONE_GAIN <= 64);
static_assert(SPEAKER_VOLUME >= 0 && SPEAKER_VOLUME <= 1);
