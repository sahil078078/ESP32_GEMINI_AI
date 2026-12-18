# JARVIS wiring diagrams aur GPIO table

Pehle overview kholein, phir jis module ko wire kar rahe hain uski image zoom karein. Ye connection diagrams hain. DevKit aur breakout ke header par pin ki jagah manufacturer ke hisaab se badal sakti hai. Har wire ko board par printed label se match karein.

![ESP32, INMP441, MAX98357A, speaker aur push button ke sabhi connections](complete-wiring.png)

## ESP32 GPIO connection table

Direction ESP32 ke nazariye se hai. Mic aur amp ke clocks ESP32 generate karta hai. GPIO assignments ka firmware reference [config.h](../../include/config.h) hai.

| ESP32 pin | Doosra endpoint | Direction | Signal / kaam |
| --- | --- | --- | --- |
| GPIO2 | Onboard LED, agar fitted hai | Output | Recording indicator |
| GPIO14 | MAX98357A LRC | Output → amp | I2S1 word select |
| GPIO22 | MAX98357A DIN | Output → amp | I2S1 audio samples |
| GPIO25 | INMP441 WS | Output → mic | I2S0 word select |
| GPIO26 | INMP441 SCK | Output → mic | I2S0 bit clock |
| GPIO27 | MAX98357A BCLK | Output → amp | I2S1 bit clock |
| GPIO32 | Push button ka ek contact, doosra GND | Input ← switch | Internal pull-up, press par LOW |
| GPIO33 | INMP441 SD | Input ← mic | I2S0 audio samples |

## Images aur unka use

| Image | Kya dekhein |
| --- | --- |
| [Complete wiring](complete-wiring.png) | Poore project ki wiring ek sheet mein |
| [Power distribution](power.png) | Supply ka 5V, board ka 3V3 aur common ground |
| [INMP441 microphone](microphone.png) | Chhe mic connections, left channel select aur data direction |
| [MAX98357A aur speaker](amplifier-speaker.png) | Teen I2S signals, amp power aur speaker ke dono terminals |
| [Push button aur LED](button-led.png) | Normally open switch, pressed/released levels aur optional LED |
| [JARVIS voice flow](voice-flow.png) | Button se Gemini answer, TTS playback aur agle turn tak |

Pehli baar assembly ke liye [wiring instructions](../WIRING.md) padhein. Wiring ke baad [test modes](../TESTING.md) se ek baar mein ek module check karein.
