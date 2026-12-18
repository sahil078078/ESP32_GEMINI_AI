# Google AI Studio aur API settings

1. Google AI Studio kholkar sign in karein. **API Keys** mein apna project select ya import karein, phir **Create API key** se project ke liye key banayein. Key ko private rakhein. [AI Studio keys](https://aistudio.google.com/apikey) · [Google key guide](https://ai.google.dev/gemini-api/docs/api-key)
2. Project tier aur rate limits dekhein. Free-only use ke liye Free Tier project choose karein aur billing upgrade skip karein. Pricing mein dono model IDs ke **Standard → Free Tier** input/output rows check karein. 18 December 2026 ko dono ke liye free input aur output listed the. Account, region aur per-model quota live access tay karte hain. Free-tier content ka use Google product improvement ke liye kar sakta hai. [Pricing](https://ai.google.dev/gemini-api/docs/pricing) · [Rate limits](https://ai.google.dev/gemini-api/docs/rate-limits)
3. Project root se PowerShell mein `Copy-Item include/secrets.example.h include/secrets.h` karein, agar private file pehle se maujood nahi hai. `WIFI_SSID`, `WIFI_PASSWORD` aur `GEMINI_API_KEY` mein apni values bharein. Changes ke baad rebuild aur upload chahiye.
4. `include/config.h` mein voice default `Kore` hai. Neeche diye models ko badalte waqt unki input/output modalities, REST settings aur pricing dobara check karein. [Model directory](https://ai.google.dev/gemini-api/docs/models)

| Kaam            | Config default              | Request aur response                                                             |
| --------------- | --------------------------- | -------------------------------------------------------------------------------- |
| Sawaal samajhna | `gemini-3.1-flash-lite`     | Inline Base64 `audio/wav` + short-answer prompt, response mein candidate text    |
| Jawaab bolna    | `gemini-3.8-flash-lite-tts` | Text aur single voice, `responseModalities: ["AUDIO"]`, response mein Base64 WAV |

Dono calls `POST https://generativelanguage.googleapis.com/v1beta/models/{model}:generateContent` use karte hain. Key `x-goog-api-key` header mein jaati hai. TTS ke default unary response ka format 24 kHz mono 16-bit PCM in WAV hai. Firmware RIFF, fmt, data length, channel count, signed PCM format aur actual rate check karta hai. Kisi badle hue model se unsupported MIME/container aaye to playback error milta hai. [Audio input](https://ai.google.dev/gemini-api/docs/audio) · [GenerateContent REST](https://ai.google.dev/api/generate-content) · [Speech generation](https://ai.google.dev/gemini-api/docs/speech-generation) · [TTS model](https://ai.google.dev/gemini-api/docs/models/gemini-3.8-flash-lite-tts)

Agar project mein TTS free quota zero hai, `Mode::Audio` se sawaal bhejkar jawaab Serial par dekhein. `Mode::Mock` offline playback ke liye hai. Real Gemini voice ke liye eligible project mein TTS quota available hona zaroori hai.

## Key aur HTTPS

Audio upload aur TTS alag HTTPS calls hain. Dono ko device states ke saath dekhne ke liye [voice flow diagram](diagrams/voice-flow.png) kholein.

ESP32 khud Google ko authenticate karta hai, isliye flashed firmware mein Wi-Fi password aur API key recover ho sakte hain. Git ignore local header ko repo se baahar rakhta hai. Compiled binary, ELF aur flash dump bhi private rakhein. Project key ko Gemini API tak restrict karein jahan account support de, quota monitor karein aur exposure par key rotate karke board reflash karein. [API key security](https://ai.google.dev/gemini-api/docs/api-key)

Board NTP se UTC leta hai. HTTPS client hostname aur trusted CA chain verify karta hai. Pinned Arduino SDK ki certificate bundle ke saath firmware peer certificates ka validity interval bhi UTC se check karta hai. Redirect follow karna disabled hai. Trust-store updates ke liye framework aur firmware ko saath verify karke update karein.
