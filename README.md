# JARVIS on ESP32 WROOM-32

Button daba kar sawaal boliye. Release karte hi ESP32 recorded WAV ko Google Gemini par bhejta hai. Chhota sa jawaab Serial Monitor par dikhta hai aur Gemini ki banayi awaaz speaker par chalti hai. Upload ke baad DevKit, mic, amplifier, speaker, button, regulated power aur Internet wala 2.4 GHz Wi-Fi hi chahiye. Gemini tak audio aur jawaab seedhe HTTPS par jaate hain.

## Pehli baar setup

1. Power hata kar neeche wali wiring complete karein. Speaker ke dono taar amplifier ke speaker terminals par lagayein. [Wiring aur power](docs/WIRING.md)
2. VS Code mein yeh folder kholein. PlatformIO extension mein board environment `esp32dev` select karein. Project Arduino-ESP32 4.0.0 aur Espressif32 platform 9.0.0 use karta hai. Wi-Fi, I2S, HTTP aur TLS libraries framework mein hain.
3. Pehle offline check ke liye `include/config.h` mein `#define JARVIS_MODE Mode::Mock` karein. Is mode mein button, recording aur streaming playback check hote hain. Wi-Fi credentials ki zaroorat sirf online modes mein hai.
4. Live use ke liye Google AI Studio mein free-tier project choose karke API key banayein. Dono models ki quota check karein. [API setup](docs/API_SETUP.md)
5. `include/secrets.example.h` ko copy karke `include/secrets.h` banayein. Apna SSID, password aur Gemini API key placeholders ki jagah likhein. Personal settings ki yeh file Git ignore karta hai.
6. Full assistant ke liye mode `Mode::Assistant` set karein. PlatformIO toolbar ka **Build** button firmware compile karta hai. Upload ke liye board ko USB data cable se lagakar **Upload** choose karein. **Serial Monitor** kholein aur baud rate 115200 rakhein.

PlatformIO terminal mein yahi commands chalti hain. Pehli command sirf build karti hai.

```sh
pio run -e esp32dev
pio run -e esp32dev -t upload
pio device monitor -b 115200
```

## Wiring ek nazar mein

![JARVIS ke mic, amp, speaker, button aur power connections](docs/diagrams/complete-wiring.png)

Har module ki alag image aur ESP32 pin-wise lookup [diagram gallery aur GPIO table](docs/diagrams/README.md) mein hai.

| Module       | Board se connection                                                             |
| ------------ | ------------------------------------------------------------------------------- |
| INMP441      | VDD → 3V3, GND aur L/R → GND, SCK → GPIO26, WS → GPIO25, SD → GPIO33            |
| MAX98357A    | VIN → regulated 5V, GND → common GND, BCLK → GPIO27, LRC → GPIO14, DIN → GPIO22 |
| 8 Ω speaker  | Positive → SPK+, negative → SPK−                                                |
| Button       | Ek side GPIO32, doosri side GND. Internal pull-up enabled hai.                  |
| Optional LED | GPIO2, recording ke waqt on. Board par LED na ho to `LED_PIN = -1` karein.      |

## Ek poora turn

Power on hone par Wi-Fi IP, time sync, dono I2S ports aur `IDLE` dekhein. Button dabaayein, recording LED jalne par mic ke paas boliye, phir chhod dein. Limit tak pahunchne par recording apne aap rukti hai. Processing aur playback ke dauran mic band rehta hai. Agle sawaal ke liye `IDLE` ke baad button phir se dabaayein. Hindi ke liye “Aasmaan neela kyun hai?”, English ke liye “What is the moon?” aur Gujarati ke liye “આકાશ વાદળી કેમ છે?” try kar sakte hain.

## Settings aur memory

`include/config.h` mein model IDs, voice, GPIO, naam, system instruction, Wi-Fi/HTTPS timeouts, mic gain aur speaker volume milenge. Gain digital PCM par lagta hai. Speaker volume 0 se 1 tak hai aur startup default 0.12 hai. Model ko ek ya do chhote vaakya bolne ka instruction milta hai.

16 kHz mono recording mein 32,000 bytes per second lagte hain. Teen seconds ke WAV ko 96,044 contiguous bytes chahiye. Usi data ka Base64 wire par 128,060 bytes hai. Firmware Base64 ko 384-byte slices se banata hai. Recording allocation ke baad 80 KiB free internal heap aur 36 KiB ka ek free block TLS ke liye rakhne ki koshish karta hai. Heap fragmented ho to recording limit 250 ms ke steps mein ghategi aur Serial par reason milega. Ye reserves estimates hain. Real handshake peak Google ki certificate chain aur network stack par depend karta hai.

Upload body mein aakhri audio slice encode hote hi WAV release hota hai. Pehla HTTPS client close hone par doosra TTS request shuru hota hai. HTTP library chunk framing hataati hai. JSON reader 1 KiB mein padhta hai, phir Base64 decoder WAV header aur PCM samples nikaalta hai. I2S ko ek baar mein adhiktam 192 mono samples diye jaate hain. Board par audio file save karne ki zaroorat nahi hai. Runtime mein heap, largest block aur minimum heap Serial par dekhein.

## Testing aur problems

Boot, button, mic RMS/peak, speaker tone, Wi-Fi, Gemini text, recorded question, TTS, mock aur full assistant sab alag select kar sakte hain. Pehle offline tests, phir live API modes use karein. [Testing guide](docs/TESTING.md)

Agar `IDLE` na aaye, last state aur uske baad ka message dekhein. Wi-Fi/time failure, quota, silent speaker aur low heap ke liye specific checks diye hain. [Troubleshooting](docs/TROUBLESHOOTING.md)

## Code ka map

| Files                                                 | Kaam                                                    |
| ----------------------------------------------------- | ------------------------------------------------------- |
| `main.cpp`, `app_state.cpp`                           | Button, selected mode aur device states                 |
| `i2s_port.cpp`, `audio_input.cpp`, `audio_output.cpp` | Digital audio clocks, mic capture aur speaker           |
| `wifi_manager.cpp`, `gemini_client.cpp`               | Wi-Fi, time, certificate verification aur REST requests |
| `base64_stream.cpp`, `wav.cpp`, `gemini_response.cpp` | Incremental audio aur JSON processing                   |
| `mock.cpp`, `test/host_audio.cpp`                     | Offline fixtures aur desktop validation                 |

Is board par USB upload, Wi-Fi, time sync, dono I2S controllers ka initialization aur `IDLE` tak boot verify hua hai. Mic ki actual recording, speaker ki awaaz aur live Gemini turn ki verification baaki hai. Firmware image mein credentials hote hain. Key wala binary private rakhein.
