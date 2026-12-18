#pragma once
#include "gemini_response.h"
#include "audio_input.h"

bool askGemini(Recording *recording, Reply &reply);
bool speakGemini(const char *text, PcmSink &speaker);
bool mockAnswer(Reply &reply);
bool mockSpeech(PcmSink &speaker);
