# Test modes

Wiring check karne ke liye [module diagrams aur GPIO table](diagrams/README.md) kholein. Full assistant test mein Serial Monitor ke states ko [voice flow diagram](diagrams/voice-flow.png) ke saath padhein.

`include/config.h` mein `#define JARVIS_MODE Mode::Assistant` wali line mein neeche ka mode select karein. Har mode change ke baad build aur upload karein. Board ko reset karke 115200 baud monitor kholein. Serial ke bina bhi full assistant kaam karne ke liye bana hai.

| Mode | Aap kya karein | Expected result |
| --- | --- | --- |
| `Mode::Boot` | Sirf board ko power dein | Boot, heap, mode aur IDLE |
| `Mode::Button` | GPIO32 button press aur release karein | Ek debounced Pressed aur ek Released |
| `Mode::Mic` | Mic ke paas boliye, phir chup rahein | Har lagbhag 0.5 s RMS aur peak. Speech par values badhni chahiye. |
| `Mode::Speaker` | Button ek baar dabaayein | 440 Hz ka aadhe second ka low-volume tone |
| `Mode::Mock` | Button hold, boliye, release karein | Recording size, fixed mock reply aur quarter-second chime. Network aur quota ki zaroorat nahi. |
| `Mode::Wifi` | Wi-Fi credentials set karke boot karein | IP aur clock ready. Internet/NTP use hota hai, Gemini call nahi hoti. |
| `Mode::Text` | Button dabaayein | Ek Gemini text request. Serial par introduction. |
| `Mode::Audio` | Button hold karke short sawaal boliye | Ek audio-understanding request. Jawaab Serial par. |
| `Mode::Tts` | Button dabaayein | Ek TTS request se fixed English sentence speaker par. |
| `Mode::Assistant` | IDLE par hold, boliye, release karein | Audio understanding, text, TTS, PLAYING, phir IDLE. Successful turn do API requests use karta hai. |

Mock response synthetic hai. Uski chime JSON, Base64, WAV aur I2S output path exercise karti hai. Mic ki quality judge karne ke liye Mic mode ki readings aur live Audio mode mein samjhe gaye sawaal ko dekhein. Full assistant mein button teen seconds se zyada daba kar bhi dekhein. Limit par ek hi turn hona chahiye. Processing ke dauran daba kar rakhe hue button se agla turn shuru karne ke liye release aur fresh press chahiye.

Wi-Fi reconnect check karne ke liye Wifi mode mein router ko kuch der band karke wapas on karein. Device teen bounded attempts karta hai. Attempts khatam ho jaayein to router ready hone ke baad button se retry karein.

## Desktop par offline tests

Project root ke PlatformIO terminal mein pehle `pio run -e esp32dev` karein. Windows par MinGW g++ available ho to ye commands chalayein.

```powershell
g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude test/host_audio.cpp src/base64_stream.cpp src/wav.cpp src/gemini_response.cpp src/mock.cpp -o .pio/host_audio.exe
& .pio/host_audio.exe
```

Tests known Base64 vectors, 799 round trips, invalid padding, WAV header ke saare 44 bytes, odd-sized extra chunks, signed PCM extremes, truncated audio, JSON escapes, Hindi/Gujarati code points, reply limit aur mock response check karte hain. Offline speaker sink ko exactly 6,000 samples at 24 kHz milne chahiye. Is test mein PC ka sound device use nahi hota.

## Is workspace mein validation

18 December 2026 ko `esp32dev` release firmware Arduino-ESP32 4.0.0 par build hua. PlatformIO ne 1,187,083 / 1,310,720 bytes application flash aur 53,716 / 327,680 bytes static RAM report ki. Native C++ offline suite pass hui. Build placeholder credentials ke saath hua, aur full HTTPS implementation linked hai. Credentials, mode aur settings change hone par sizes thode badal sakte hain.

Runtime par loop-task stack 14 KiB hai. I2S RX/TX DMA payload lagbhag 4 KiB + 2 KiB hai, driver overhead alag hai. Full input WAV adhiktam 96,044 bytes hai. Wi-Fi/TLS allocations, task stacks aur heap fragmentation ka actual effect board ke boot, ready, TLS connected aur after HTTPS logs mein dekhein. Static RAM percentage se maximum recording duration decide nahi hoti.

Ek alag offline writer check mein actual request builder ko partial writes wale fake transport se chalaya gaya. Text request, 96,044-byte WAV request aur quotes/newline wale TTS request ka JSON parse hua. Content-Length, Base64 WAV payload aur recording buffer release bhi verify hue.

Configured firmware ka upload COM11 par successful raha aur flasher ne written data ka hash verify kiya. Reset ke baad board ne Wi-Fi join kiya, clock ready report ki, I2S0 RX aur I2S1 TX initialize kiye aur lagbhag 6.2 seconds mein `IDLE` report kiya. COM number doosre PC ya USB setup par badal sakta hai.

Mic ki actual recording, audible playback, live TLS/chunked delivery aur Gemini question-to-speech turn ki verification baaki hai. Inke liye kram se Mic, Speaker, Audio, Tts aur Assistant modes use kar sakte hain.
